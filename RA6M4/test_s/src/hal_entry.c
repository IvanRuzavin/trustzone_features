#include "mcu.h"
#include "core_header.h"
#include "delays.h"

#include "board/board.h"
#include "ipsdisplay2.h"
#include "ipsdisplay2_resources.h"

#include <stdint.h>
#ifndef BSP_FEATURE_TZ_NS_OFFSET
#define BSP_FEATURE_TZ_NS_OFFSET (0x10000000UL)
#endif
#ifndef BSP_TZ_CFG_FLASH_NS_START
#define BSP_TZ_CFG_FLASH_NS_START (0x00080000UL)
#endif
#ifndef BSP_CMSE_NONSECURE_ENTRY
#define BSP_CMSE_NONSECURE_ENTRY __attribute__((cmse_nonsecure_entry))
#endif
#ifndef BSP_CMSE_NONSECURE_CALL
#define BSP_CMSE_NONSECURE_CALL __attribute__((cmse_nonsecure_call))
#endif
#ifndef FSP_CPP_HEADER
#define FSP_CPP_HEADER
#define FSP_CPP_FOOTER
#endif


#if BSP_TZ_SECURE_BUILD

#ifndef MIKROBUS_POSITION_IPSDISPLAY2
 #define MIKROBUS_POSITION_IPSDISPLAY2    MIKROBUS_1
#endif

#define TZ_DEMO_SECRET_VALUE              (0xDEADBEEFU)
#define TZ_DEMO_FAULT_NS_BUS              (1U)
#define TZ_DEMO_FAULT_NS_HARD             (2U)
#define TZ_DEMO_FAULT_NS_MEMMANAGE        (3U)
#define TZ_DEMO_FAULT_NS_USAGE            (4U)

/* Use the BSP-generated TrustZone boundary so Secure and Non-secure code agree. */
#define NS_FLASH_START \
    ((uint32_t const *) (((uint32_t) BSP_TZ_CFG_FLASH_NS_START) | BSP_FEATURE_TZ_NS_OFFSET))

typedef void (*bsp_nonsecure_func_t)(void) BSP_CMSE_NONSECURE_CALL;

static ipsdisplay2_t g_ipsdisplay2;
static volatile uint32_t g_secure_secret = TZ_DEMO_SECRET_VALUE;
static volatile uint8_t g_display_ready;

static void nonsecure_enter(void);
static void tz_display_init(void);
static void tz_display_text(uint16_t y, char const * p_text, uint16_t color);
static void tz_u32_to_hex(uint32_t value, char output[11]);
static void tz_display_value(uint16_t y, char const * p_label, uint32_t value, uint16_t color);
static void tz_show_fault_screen(char const * p_fault_name, uint32_t status, uint32_t address);
static void tz_enable_fault_handlers(void);

/* NSC API exported to the Non-secure image through secure.o. */
BSP_CMSE_NONSECURE_ENTRY void tz_demo_nonsecure_started(void);
BSP_CMSE_NONSECURE_ENTRY uint32_t tz_demo_prepare_illegal_access(void);
BSP_CMSE_NONSECURE_ENTRY void tz_demo_report_nonsecure_fault(uint32_t fault_kind,
                                                              uint32_t status,
                                                              uint32_t address);
BSP_CMSE_NONSECURE_ENTRY void tz_demo_report_protection_failure(uint32_t address, uint32_t value);

/* Strong exception handlers override the weak handlers from the Renesas startup file. */
void SecureFault_Handler(void);
void HardFault_Handler(void);
void BusFault_Handler(void);
void MemManage_Handler(void);

static void nonsecure_enter(void)
{
    uint32_t const * p_ns_vt = NS_FLASH_START;
    bsp_nonsecure_func_t p_ns_reset = (bsp_nonsecure_func_t) p_ns_vt[1];

    /* Point the Non-secure VTOR at the NS vector table and initialize its MSP. */
    SCB_NS->VTOR = (uint32_t) p_ns_vt;
    __TZ_set_MSP_NS(p_ns_vt[0]);
    __DSB();
    __ISB();

    /* Jump to the Non-secure Reset_Handler. This should not return. */
    p_ns_reset();
}

static void tz_display_text(uint16_t y, char const * p_text, uint16_t color)
{
    ipsdisplay2_point_t point;

    point.x = 8U;
    point.y = y;

    (void) ipsdisplay2_write_string(&g_ipsdisplay2,
                                    point,
                                    (uint8_t *) p_text,
                                    color);
}

static void tz_u32_to_hex(uint32_t value, char output[11])
{
    static char const hex_digits[] = "0123456789ABCDEF";

    output[0] = '0';
    output[1] = 'x';

    for (uint32_t i = 0U; i < 8U; i++)
    {
        uint32_t shift = 28U - (i * 4U);
        output[2U + i] = hex_digits[(value >> shift) & 0x0FU];
    }

    output[10] = '\0';
}

static void tz_display_value(uint16_t y, char const * p_label, uint32_t value, uint16_t color)
{
    char value_text[11];

    tz_u32_to_hex(value, value_text);
    tz_display_text(y, p_label, color);
    tz_display_text((uint16_t) (y + 18U), value_text, color);
}

static void tz_display_init(void)
{
    ipsdisplay2_cfg_t cfg;

    ipsdisplay2_cfg_setup(&cfg);
    IPSDISPLAY2_MAP_MIKROBUS(cfg, MIKROBUS_POSITION_IPSDISPLAY2);

    if (SPI_MASTER_ERROR == ipsdisplay2_init(&g_ipsdisplay2, &cfg))
    {
        for (;;)
        {
            __NOP();
        }
    }

    if (IPSDISPLAY2_ERROR == ipsdisplay2_default_cfg(&g_ipsdisplay2))
    {
        for (;;)
        {
            __NOP();
        }
    }

    ipsdisplay2_set_font(&g_ipsdisplay2, IPSDISPLAY2_FONT_8X16);
    g_display_ready = 1U;

    (void) ipsdisplay2_fill_screen(&g_ipsdisplay2, IPSDISPLAY2_COLOR_BLACK);
    tz_display_text(20U, "TRUSTZONE DEMO", IPSDISPLAY2_COLOR_CYAN);
    tz_display_text(58U, "SECURE BOOT", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(82U, "STATUS: OK", IPSDISPLAY2_COLOR_LIME);
    tz_display_text(130U, "Starting", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(150U, "Non-secure app...", IPSDISPLAY2_COLOR_WHITE);
}

static void tz_enable_fault_handlers(void)
{
    /* Keep configurable faults separate instead of escalating immediately to HardFault. */
    SCB->SHCSR |= SCB_SHCSR_SECUREFAULTENA_Msk |
                  SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_MEMFAULTENA_Msk;

    /* Do the same for the Non-secure state. */
    SCB_NS->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk |
                     SCB_SHCSR_MEMFAULTENA_Msk;

    __DSB();
    __ISB();
}

static void tz_show_fault_screen(char const * p_fault_name, uint32_t status, uint32_t address)
{
    __disable_irq();

    if (0U != g_display_ready)
    {
        (void) ipsdisplay2_fill_screen(&g_ipsdisplay2, IPSDISPLAY2_COLOR_RED);
        tz_display_text(14U, "TRUSTZONE VIOLATION", IPSDISPLAY2_COLOR_WHITE);
        tz_display_text(42U, "ACCESS BLOCKED", IPSDISPLAY2_COLOR_YELLOW);
        tz_display_text(76U, p_fault_name, IPSDISPLAY2_COLOR_WHITE);
        tz_display_value(108U, "STATUS", status, IPSDISPLAY2_COLOR_WHITE);
        tz_display_value(158U, "ADDRESS", address, IPSDISPLAY2_COLOR_WHITE);
        tz_display_text(214U, "PROTECTION WORKING", IPSDISPLAY2_COLOR_YELLOW);
    }

    for (;;)
    {
        __NOP();
    }
}

void hal_entry(void)
{
    tz_enable_fault_handlers();
    tz_display_init();

    Delay_ms(1200U);
    nonsecure_enter();

    /* nonsecure_enter() should never return. */
    tz_show_fault_screen("NS RETURNED", 0U, 0U);
}

FSP_CPP_HEADER

BSP_CMSE_NONSECURE_ENTRY void tz_demo_nonsecure_started(void)
{
    (void) ipsdisplay2_fill_screen(&g_ipsdisplay2, IPSDISPLAY2_COLOR_BLACK);
    tz_display_text(18U, "TRUSTZONE DEMO", IPSDISPLAY2_COLOR_CYAN);
    tz_display_text(56U, "NON-SECURE ACTIVE", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(90U, "NSC CALL", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(114U, "ALLOWED", IPSDISPLAY2_COLOR_LIME);
    tz_display_text(158U, "Secure gateway", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(178U, "works correctly", IPSDISPLAY2_COLOR_WHITE);
}

BSP_CMSE_NONSECURE_ENTRY uint32_t tz_demo_prepare_illegal_access(void)
{
    uint32_t secure_address = (uint32_t) &g_secure_secret;

    (void) ipsdisplay2_fill_screen(&g_ipsdisplay2, IPSDISPLAY2_COLOR_BLACK);
    tz_display_text(14U, "DIRECT ACCESS TEST", IPSDISPLAY2_COLOR_CYAN);
    tz_display_text(48U, "NS will read", IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(68U, "Secure SRAM", IPSDISPLAY2_COLOR_YELLOW);
    tz_display_value(104U, "TARGET", secure_address, IPSDISPLAY2_COLOR_WHITE);
    tz_display_text(170U, "This must FAULT", IPSDISPLAY2_COLOR_RED);
    tz_display_text(196U, "Attempting now...", IPSDISPLAY2_COLOR_WHITE);

    return secure_address;
}

BSP_CMSE_NONSECURE_ENTRY void tz_demo_report_nonsecure_fault(uint32_t fault_kind,
                                                              uint32_t status,
                                                              uint32_t address)
{
    char const * p_fault_name = "NS FAULT";

    switch (fault_kind)
    {
        case TZ_DEMO_FAULT_NS_BUS:
        {
            p_fault_name = "NS BUSFAULT";
            break;
        }

        case TZ_DEMO_FAULT_NS_HARD:
        {
            p_fault_name = "NS HARDFAULT";
            break;
        }

        case TZ_DEMO_FAULT_NS_MEMMANAGE:
        {
            p_fault_name = "NS MEM FAULT";
            break;
        }

        case TZ_DEMO_FAULT_NS_USAGE:
        {
            p_fault_name = "NS USAGEFAULT";
            break;
        }

        default:
        {
            break;
        }
    }

    tz_show_fault_screen(p_fault_name, status, address);
}


BSP_CMSE_NONSECURE_ENTRY void tz_demo_report_protection_failure(uint32_t address, uint32_t value)
{
    __disable_irq();

    (void) ipsdisplay2_fill_screen(&g_ipsdisplay2, IPSDISPLAY2_COLOR_YELLOW);
    tz_display_text(18U, "TRUSTZONE TEST", IPSDISPLAY2_COLOR_RED);
    tz_display_text(48U, "FAILED", IPSDISPLAY2_COLOR_RED);
    tz_display_text(82U, "NS READ SECURE RAM", IPSDISPLAY2_COLOR_RED);
    tz_display_value(116U, "TARGET", address, IPSDISPLAY2_COLOR_RED);
    tz_display_value(166U, "VALUE READ", value, IPSDISPLAY2_COLOR_RED);

    for (;;)
    {
        __NOP();
    }
}

FSP_CPP_FOOTER

void SecureFault_Handler(void)
{
    uint32_t sfsr = SAU->SFSR;
    uint32_t sfar = SAU->SFAR;

    tz_show_fault_screen("SECUREFAULT", sfsr, sfar);
}

void HardFault_Handler(void)
{
    tz_show_fault_screen("S HARDFAULT", SCB->HFSR, SAU->SFAR);
}

void BusFault_Handler(void)
{
    tz_show_fault_screen("S BUSFAULT", SCB->CFSR, SCB->BFAR);
}

void MemManage_Handler(void)
{
    tz_show_fault_screen("S MEM FAULT", SCB->CFSR, SCB->MMFAR);
}

#endif /* BSP_TZ_SECURE_BUILD */
