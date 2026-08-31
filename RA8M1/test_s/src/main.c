#include <stdint.h>
#include <arm_cmse.h>
#include "mcu.h"
#include "core_header.h"
#include "delays.h"
#include "board/board.h"
#include "drv/drv_digital_in.h"
#include "drv/drv_digital_out.h"
#include "ipsdisplay2.h"
#include "ipsdisplay2_resources.h"
#include "tz_demo_config.h"

#ifndef MIKROBUS_POSITION_IPSDISPLAY2
#define MIKROBUS_POSITION_IPSDISPLAY2 MIKROBUS_1
#endif
#ifndef BSP_TZ_CFG_FLASH_NS_START
#define BSP_TZ_CFG_FLASH_NS_START 0x02100000UL
#endif
#ifndef BSP_FEATURE_TZ_NS_OFFSET
#define BSP_FEATURE_TZ_NS_OFFSET 0x10000000UL
#endif
#ifndef BSP_TZ_CFG_NSC_SIZE
#define BSP_TZ_CFG_NSC_SIZE 0x00008000UL
#endif
#ifndef BSP_TZ_REG_CFSAMONA
#define BSP_TZ_REG_CFSAMONA 0x00100000UL
#endif
#ifndef BSP_TZ_REG_DFSAMON
#define BSP_TZ_REG_DFSAMON 0x00000800UL
#endif
#ifndef BSP_TZ_REG_SRAMSABAR0
#define BSP_TZ_REG_SRAMSABAR0 0x00060000UL
#endif
#ifndef BSP_TZ_REG_SRAMSABAR1
#define BSP_TZ_REG_SRAMSABAR1 0x00060000UL
#endif
#ifndef BSP_TZ_REG_STBRAMSABAR
#define BSP_TZ_REG_STBRAMSABAR 0x00000400UL
#endif

#define DEMO_HOLD_MS                  5000U
#ifndef TZ_DEMO_AUTO_ADVANCE
#define TZ_DEMO_AUTO_ADVANCE          1
#endif
#ifndef TZ_DEMO_NEXT_PIN
#define TZ_DEMO_NEXT_PIN              BUTTON1
#endif
#ifndef TZ_DEMO_WAIT_LED_PIN
#define TZ_DEMO_WAIT_LED_PIN          LED1
#endif
#define NS_VECTOR_ALIAS               (BSP_TZ_CFG_FLASH_NS_START | BSP_FEATURE_TZ_NS_OFFSET)
#define TZ_CODE_S_BASE                0x02000000UL
#define TZ_CODE_NS_ALIAS_BASE         0x12000000UL
#define TZ_DFLASH_S_BASE              0x27000000UL
#define TZ_DFLASH_NS_ALIAS_BASE       0x37000000UL
#define TZ_SRAM_S_BASE                0x22000000UL
#define TZ_SRAM_NS_ALIAS_BASE         0x32000000UL
#define TZ_STBY_S_BASE                0x26000000UL
#define TZ_STBY_NS_ALIAS_BASE         0x36000000UL

#define TZ_SRAM0_OFFSET               0x00000000UL
#define TZ_SRAM0_SIZE                 0x00060000UL
#define TZ_SRAM1_OFFSET               0x00060000UL
#define TZ_SRAM1_SIZE                 0x00080000UL
#define TZ_STBY_SIZE                  0x00000400UL

#define TZ_STANDBY_BOUNDARY_MASK      0x00007F80UL
#define TZ_BAR_X                      10U
#define TZ_BAR_Y                      126U
#define TZ_BAR_W                      220U
#define TZ_BAR_H                      24U

typedef void (*ns_reset_t)(void) __attribute__((cmse_nonsecure_call));

typedef struct
{
    uint32_t s_only;
    uint32_t nsc;
    uint32_t ns;
} tz_parts_t;

typedef struct
{
    const char *name;
    tz_parts_t parts;
    uint32_t expected_reg;
    uint32_t actual_reg;
    uint32_t ns_probe_address;
    uint32_t ns_probe_available;
    uint32_t extra_pass;
    const char *extra_label;
} tz_region_test_t;

typedef enum
{
    TZ_ACCESS_CODE_FLASH = 0U,
    TZ_ACCESS_DATA_FLASH = 1U,
    TZ_ACCESS_SRAM0 = 2U,
    TZ_ACCESS_SRAM1 = 3U,
    TZ_ACCESS_STANDBY = 4U,
    TZ_ACCESS_COUNT = 5U
} tz_access_region_t;

typedef enum
{
    TZ_ACCESS_MODE_NA = 0U,
    TZ_ACCESS_MODE_ARCH_BLOCK = 1U,
    TZ_ACCESS_MODE_LIVE_READ = 2U,
    TZ_ACCESS_MODE_LIVE_RW = 3U
} tz_access_mode_t;

#define TZ_SECRET_CODE      0xC0DEF00DUL
#define TZ_SECRET_DFLASH    0xDA7AF1A5UL
#define TZ_SECRET_SRAM0     0x5A0C0DE1UL
#define TZ_SECRET_SRAM1     0x5A1C0DE2UL
#define TZ_SECRET_STANDBY   0x57B1CAFEUL
#define TZ_ATTACK_PATTERN   0xA5A55A5AUL
#define TZ_FAULT_PHASE_MASK 0x00000007UL
#define TZ_FAULT_BUS        0x00000100UL
#define TZ_FAULT_MEM        0x00000200UL
#define TZ_FAULT_HARD       0x00000400UL
#define TZ_FAULT_SECURE     0x00000800UL
#define TZ_SFSR_AUVIOL      0x00000008UL
#define TZ_EXC_RETURN_S     0x00000040UL

__attribute__((used, section(".rodata.tz_demo_secret")))
static const uint32_t secure_code_secret = TZ_SECRET_CODE;

#if (TZ_GUI_DFLASH_S_BYTES >= 4U)
__attribute__((used, section(".data_flash"), aligned(4)))
static const uint32_t secure_dflash_secret = TZ_SECRET_DFLASH;
#endif

static volatile uint32_t secure_sram0_secret = TZ_SECRET_SRAM0;

static ipsdisplay2_t display;
static volatile uint32_t display_ready;
static volatile uint32_t nsc_gateway_seen;
static volatile uint32_t walkthrough_pass_count;
static volatile uint32_t walkthrough_test_count;
static volatile uint32_t access_pass_count;
static volatile uint32_t access_test_count;
static volatile uint32_t access_probe_region;
static volatile uint32_t access_probe_mode;
static volatile uint32_t access_probe_address;
static volatile uint32_t access_probe_backing_address;
static volatile uint32_t access_probe_secret;
static uint32_t access_probe_saved_demcr;
static uint32_t access_probe_demcr_saved;
static volatile uint32_t access_probe_secure_fault_mask;
static volatile uint32_t access_probe_secure_sfsr;
static volatile uint32_t access_probe_secure_sfar;
static volatile uint32_t access_probe_recovery_armed;
static volatile uint32_t access_probe_ns_read_fault_site;
static volatile uint32_t access_probe_ns_read_resume;
static volatile uint32_t access_probe_ns_write_fault_site;
static volatile uint32_t access_probe_ns_write_resume;
static volatile uint32_t demo_bfhfnmins_enabled;

static void text(uint16_t y, const char *s, uint16_t c);

#if !TZ_DEMO_AUTO_ADVANCE
static digital_in_t demo_next_button;
static digital_out_t demo_wait_led;
static uint8_t demo_manual_ready;
static uint8_t demo_button_idle_level;
#endif

static void demo_screen_control_init(void)
{
#if !TZ_DEMO_AUTO_ADVANCE
    if (DIGITAL_IN_SUCCESS != digital_in_init(&demo_next_button, TZ_DEMO_NEXT_PIN))
    {
        return;
    }
    if (DIGITAL_OUT_SUCCESS != digital_out_init(&demo_wait_led, TZ_DEMO_WAIT_LED_PIN))
    {
        return;
    }
    (void) digital_out_low(&demo_wait_led);
    Delay_ms(30U);
    demo_button_idle_level = digital_in_read(&demo_next_button);
    demo_manual_ready = 1U;
#endif
}

static void demo_screen_footer(uint16_t y)
{
#if TZ_DEMO_AUTO_ADVANCE
    text(y, "AUTO NEXT: 5 SEC", IPSDISPLAY2_COLOR_WHITE);
#else
    text(y, "PRESS S1 FOR NEXT", IPSDISPLAY2_COLOR_WHITE);
#endif
}

static void demo_screen_wait(void)
{
#if TZ_DEMO_AUTO_ADVANCE
    Delay_ms(DEMO_HOLD_MS);
#else
    if (!demo_manual_ready)
    {
        /* Safe fallback if the button/LED driver could not be initialized. */
        Delay_ms(DEMO_HOLD_MS);
        return;
    }

    /* Wait for a clean transition away from the level sampled at startup.
     * This works regardless of whether the board switch is active-low or
     * active-high. LED1 blinks while waiting. */
    uint32_t blink_ms = 0U;
    while (digital_in_read(&demo_next_button) == demo_button_idle_level)
    {
        Delay_ms(20U);
        blink_ms += 20U;
        if (blink_ms >= 250U)
        {
            (void) digital_out_toggle(&demo_wait_led);
            blink_ms = 0U;
        }
    }

    Delay_ms(35U);
    while (digital_in_read(&demo_next_button) != demo_button_idle_level)
    {
        Delay_ms(10U);
    }
    Delay_ms(35U);
    (void) digital_out_low(&demo_wait_led);
#endif
}

static void text_xy(uint16_t x, uint16_t y, const char *s, uint16_t c)
{
    ipsdisplay2_point_t p = {x, y};
    (void) ipsdisplay2_write_string(&display, p, (uint8_t *) s, c);
}

static void text(uint16_t y, const char *s, uint16_t c)
{
    text_xy(8U, y, s, c);
}

static void hex32(uint32_t v, char b[11])
{
    static const char h[] = "0123456789ABCDEF";
    b[0] = '0';
    b[1] = 'x';
    for (uint32_t i = 0U; i < 8U; i++)
    {
        b[2U + i] = h[(v >> (28U - (4U * i))) & 15U];
    }
    b[10] = '\0';
}

static char *append_u32(char *p, uint32_t v)
{
    char tmp[10];
    uint32_t n = 0U;
    do
    {
        tmp[n++] = (char) ('0' + (v % 10U));
        v /= 10U;
    } while ((v != 0U) && (n < sizeof(tmp)));

    while (n != 0U)
    {
        *p++ = tmp[--n];
    }
    return p;
}

static void show_size_line(uint16_t y, const char *prefix, uint32_t bytes, uint16_t color)
{
    char b[30];
    char *p = b;
    while ((*prefix != '\0') && ((uint32_t) (p - b) < (sizeof(b) - 1U)))
    {
        *p++ = *prefix++;
    }

    if ((bytes >= 1024U) && ((bytes & 1023U) == 0U))
    {
        p = append_u32(p, bytes / 1024U);
        *p++ = ' ';
        *p++ = 'K';
        *p++ = 'B';
    }
    else
    {
        p = append_u32(p, bytes);
        *p++ = ' ';
        *p++ = 'B';
    }
    *p = '\0';
    text(y, b, color);
}

static void show_count_line(uint16_t y, const char *prefix, uint32_t value, uint16_t color)
{
    char b[30];
    char *p = b;
    while ((*prefix != '\0') && ((uint32_t) (p - b) < (sizeof(b) - 1U)))
    {
        *p++ = *prefix++;
    }
    p = append_u32(p, value);
    *p = '\0';
    text(y, b, color);
}

static void show_value_inline(uint16_t y, const char *label, uint32_t value, uint16_t color)
{
    char h[11];
    char b[30];
    uint32_t i = 0U;
    hex32(value, h);
    while ((*label != '\0') && (i < sizeof(b) - 1U)) b[i++] = *label++;
    for (uint32_t j = 0U; (h[j] != '\0') && (i < sizeof(b) - 1U); ++j) b[i++] = h[j];
    b[i] = '\0';
    text(y, b, color);
}

static void fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((w == 0U) || (h == 0U)) return;
    for (uint16_t row = 0U; row < h; ++row)
    {
        ipsdisplay2_point_t a = {x, (uint16_t) (y + row)};
        ipsdisplay2_point_t b = {(uint16_t) (x + w - 1U), (uint16_t) (y + row)};
        (void) ipsdisplay2_draw_line(&display, a, b, color);
    }
}

static uint16_t scaled_width(uint32_t bytes, uint32_t total)
{
    if ((bytes == 0U) || (total == 0U)) return 0U;
    uint32_t w = ((uint64_t) bytes * TZ_BAR_W) / total;
    if (w == 0U) w = 1U;
    if (w > TZ_BAR_W) w = TZ_BAR_W;
    return (uint16_t) w;
}

static void draw_partition_bar_at(tz_parts_t p, uint16_t bar_y,
                                  uint32_t probe_offset, uint32_t show_probe)
{
    uint32_t total = p.s_only + p.nsc + p.ns;
    uint16_t sw = scaled_width(p.s_only, total);
    uint16_t yw = scaled_width(p.nsc, total);
    uint16_t rw;

    if ((uint32_t) sw + (uint32_t) yw > TZ_BAR_W)
    {
        if (yw > 0U) yw = (uint16_t) (TZ_BAR_W - sw);
    }
    rw = (uint16_t) (TZ_BAR_W - sw - yw);

    fill_rect(TZ_BAR_X, bar_y, sw, TZ_BAR_H, IPSDISPLAY2_COLOR_LIME);
    fill_rect((uint16_t) (TZ_BAR_X + sw), bar_y, yw, TZ_BAR_H, IPSDISPLAY2_COLOR_YELLOW);
    fill_rect((uint16_t) (TZ_BAR_X + sw + yw), bar_y, rw, TZ_BAR_H, IPSDISPLAY2_COLOR_RED);

    ipsdisplay2_point_t a = {TZ_BAR_X, bar_y};
    ipsdisplay2_point_t b = {(uint16_t) (TZ_BAR_X + TZ_BAR_W - 1U), (uint16_t) (bar_y + TZ_BAR_H - 1U)};
    (void) ipsdisplay2_draw_rectangle(&display, a, b, IPSDISPLAY2_COLOR_WHITE);

    if (show_probe && (total != 0U))
    {
        uint32_t clamped = (probe_offset < total) ? probe_offset : (total - 1U);
        uint16_t arrow_x = (uint16_t) (TZ_BAR_X + (((uint64_t) clamped * (TZ_BAR_W - 1U)) / total));
        uint16_t tip_y = (uint16_t) (bar_y - 2U);
        uint16_t top_y = (uint16_t) (bar_y - 18U);
        ipsdisplay2_point_t v0 = {arrow_x, top_y};
        ipsdisplay2_point_t v1 = {arrow_x, tip_y};
        ipsdisplay2_point_t l0 = {(uint16_t) ((arrow_x > 5U) ? (arrow_x - 5U) : 0U), (uint16_t) (tip_y - 6U)};
        ipsdisplay2_point_t r0 = {(uint16_t) (arrow_x + 5U), (uint16_t) (tip_y - 6U)};
        (void) ipsdisplay2_draw_line(&display, v0, v1, IPSDISPLAY2_COLOR_WHITE);
        (void) ipsdisplay2_draw_line(&display, l0, v1, IPSDISPLAY2_COLOR_WHITE);
        (void) ipsdisplay2_draw_line(&display, r0, v1, IPSDISPLAY2_COLOR_WHITE);
    }
}

static void draw_partition_bar(tz_parts_t p)
{
    draw_partition_bar_at(p, TZ_BAR_Y, 0U, 0U);
    text_xy(12U, 160U, "S", IPSDISPLAY2_COLOR_LIME);
    text_xy(94U, 160U, "NSC", IPSDISPLAY2_COLOR_YELLOW);
    text_xy(192U, 160U, "NS", IPSDISPLAY2_COLOR_RED);
}

static uint32_t overlap_len(uint32_t a0, uint32_t a1, uint32_t b0, uint32_t b1)
{
    uint32_t lo = (a0 > b0) ? a0 : b0;
    uint32_t hi = (a1 < b1) ? a1 : b1;
    return (hi > lo) ? (hi - lo) : 0U;
}

static tz_parts_t split_sram_bank(uint32_t bank_offset, uint32_t bank_size)
{
    tz_parts_t p;
    uint32_t secure_end = TZ_GUI_SRAM_S_ALLOC_BYTES;
    uint32_t nsc_size = TZ_GUI_SRAM_NSC_BYTES;
    uint32_t secure_only_end = (secure_end > nsc_size) ? (secure_end - nsc_size) : 0U;
    uint32_t bank_end = bank_offset + bank_size;
    uint32_t all_end = TZ_SRAM0_SIZE + TZ_SRAM1_SIZE;

    p.s_only = overlap_len(bank_offset, bank_end, 0U, secure_only_end);
    p.nsc = overlap_len(bank_offset, bank_end, secure_only_end, secure_end);
    p.ns = overlap_len(bank_offset, bank_end, secure_end, all_end);
    return p;
}

static void show_map_screen(const char *name, tz_parts_t p, uint32_t gui_secure_alloc)
{
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(8U, name, IPSDISPLAY2_COLOR_CYAN);
    text(30U, "TRUSTZONE MEMORY MAP", IPSDISPLAY2_COLOR_WHITE);
    show_size_line(58U, "GUI S = ", gui_secure_alloc, IPSDISPLAY2_COLOR_LIME);
    show_size_line(80U, "GUI NSC = ", p.nsc, IPSDISPLAY2_COLOR_YELLOW);
    show_size_line(102U, "NS = ", p.ns, IPSDISPLAY2_COLOR_RED);
    draw_partition_bar(p);
    text(188U, "GREEN=S  YELLOW=NSC", IPSDISPLAY2_COLOR_WHITE);
    demo_screen_footer(210U);
    demo_screen_wait();
}

static uint32_t ns_alias_is_nonsecure(uint32_t address)
{
    cmse_address_info_t info = cmse_TT((void *) (uintptr_t) address);
    return (0U == info.flags.secure) ? 1U : 0U;
}

static void show_test_screen(tz_region_test_t *r)
{
    uint32_t reg_match = (r->expected_reg == r->actual_reg) ? 1U : 0U;
    uint32_t ns_attr_pass = 1U;
    uint32_t pass;

    if (r->ns_probe_available)
    {
        ns_attr_pass = ns_alias_is_nonsecure(r->ns_probe_address);
    }

    pass = reg_match && ns_attr_pass && r->extra_pass;
    ++walkthrough_test_count;
    if (pass) ++walkthrough_pass_count;

    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(8U, r->name, IPSDISPLAY2_COLOR_CYAN);
    text(30U, "HARDWARE CHECK", IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(56U, "EXP ", r->expected_reg, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(78U, "ACT ", r->actual_reg, reg_match ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_YELLOW);
    text(104U, reg_match ? "BOUNDARY REG: MATCH" : "BOUNDARY REG: MISMATCH",
         reg_match ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);

    if (r->ns_probe_available)
    {
        text(130U, ns_attr_pass ? "NS ALIAS ATTR: PASS" : "NS ALIAS ATTR: FAIL",
             ns_attr_pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    }
    else
    {
        text(130U, "NS ALIAS: NO NS AREA", IPSDISPLAY2_COLOR_SILVER);
    }

    if (r->extra_label != (const char *) 0)
    {
        text(156U, r->extra_label, r->extra_pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    }

    text(188U, pass ? "RESULT: EXPECTED" : "RESULT: UNEXPECTED",
         pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    demo_screen_footer(212U);
    demo_screen_wait();
}

static uint32_t first_ns_alias(uint32_t ns_alias_base, uint32_t region_offset,
                               uint32_t bank_size, tz_parts_t p)
{
    if (p.ns == 0U) return 0U;
    return ns_alias_base + region_offset + (bank_size - p.ns);
}

static uint32_t code_nsc_sau_ok(void)
{
    uint32_t saved = SAU->RNR;
    uint32_t expected_start = TZ_CODE_S_BASE + BSP_TZ_REG_CFSAMONA - BSP_TZ_CFG_NSC_SIZE;
    uint32_t expected_limit = TZ_CODE_S_BASE + BSP_TZ_REG_CFSAMONA - 1U;
    uint32_t ok;

    SAU->RNR = 0U;
    ok = (((SAU->RBAR & SAU_RBAR_BADDR_Msk) == (expected_start & SAU_RBAR_BADDR_Msk)) &&
          ((SAU->RLAR & SAU_RLAR_LADDR_Msk) == (expected_limit & SAU_RLAR_LADDR_Msk)) &&
          (0U != (SAU->RLAR & SAU_RLAR_NSC_Msk)) &&
          (0U != (SAU->RLAR & SAU_RLAR_ENABLE_Msk))) ? 1U : 0U;
    SAU->RNR = saved;
    return ok;
}

static void apply_demo_sram_nsc_sau(void)
{
    /* NECTO currently builds a shared precompiled core, so the project-level
     * SRAM NSC size is not available when that library is compiled. The demo
     * can still mirror a non-zero GUI SRAM NSC setting by adding SAU region 4
     * from the generated setup.json value. */
    uint32_t saved = SAU->RNR;
    SAU->RNR = 4U;

    if ((TZ_GUI_SRAM_NSC_BYTES != 0U) &&
        (TZ_GUI_SRAM_S_ALLOC_BYTES >= TZ_GUI_SRAM_NSC_BYTES))
    {
        uint32_t start = TZ_SRAM_S_BASE + TZ_GUI_SRAM_S_ALLOC_BYTES - TZ_GUI_SRAM_NSC_BYTES;
        uint32_t limit = TZ_SRAM_S_BASE + TZ_GUI_SRAM_S_ALLOC_BYTES - 1U;
        SAU->RBAR = start & SAU_RBAR_BADDR_Msk;
        SAU->RLAR = (limit & SAU_RLAR_LADDR_Msk) | SAU_RLAR_NSC_Msk | SAU_RLAR_ENABLE_Msk;
    }
    else
    {
        SAU->RBAR = 0U;
        SAU->RLAR = 0U;
    }

    SAU->RNR = saved;
    __DSB();
    __ISB();
}

static uint32_t sram_nsc_sau_ok(void)
{
    if (TZ_GUI_SRAM_NSC_BYTES == 0U) return 1U;

    uint32_t saved = SAU->RNR;
    uint32_t start = TZ_SRAM_S_BASE + TZ_GUI_SRAM_S_ALLOC_BYTES - TZ_GUI_SRAM_NSC_BYTES;
    uint32_t limit = TZ_SRAM_S_BASE + TZ_GUI_SRAM_S_ALLOC_BYTES - 1U;
    uint32_t ok;
    SAU->RNR = 4U;
    ok = (((SAU->RBAR & SAU_RBAR_BADDR_Msk) == (start & SAU_RBAR_BADDR_Msk)) &&
          ((SAU->RLAR & SAU_RLAR_LADDR_Msk) == (limit & SAU_RLAR_LADDR_Msk)) &&
          (0U != (SAU->RLAR & SAU_RLAR_NSC_Msk)) &&
          (0U != (SAU->RLAR & SAU_RLAR_ENABLE_Msk))) ? 1U : 0U;
    SAU->RNR = saved;
    return ok;
}

static void run_memory_walkthrough(void)
{
    tz_parts_t _code = {
        (BSP_TZ_REG_CFSAMONA > BSP_TZ_CFG_NSC_SIZE) ?
            (BSP_TZ_REG_CFSAMONA - BSP_TZ_CFG_NSC_SIZE) : 0U,
        BSP_TZ_CFG_NSC_SIZE,
        TZ_GUI_CODE_NS_BYTES
    };
    tz_parts_t dflash = {BSP_TZ_REG_DFSAMON, 0U, TZ_GUI_DFLASH_NS_BYTES};
    tz_parts_t sram0 = split_sram_bank(TZ_SRAM0_OFFSET, TZ_SRAM0_SIZE);
    tz_parts_t sram1 = split_sram_bank(TZ_SRAM1_OFFSET, TZ_SRAM1_SIZE);
    uint32_t stby_s = BSP_TZ_REG_STBRAMSABAR & TZ_STANDBY_BOUNDARY_MASK;
    tz_parts_t stby = {stby_s, 0U, (stby_s < TZ_STBY_SIZE) ? (TZ_STBY_SIZE - stby_s) : 0U};

    tz_region_test_t t;

    walkthrough_pass_count = 0U;
    walkthrough_test_count = 0U;

    show_map_screen("CODE FLASH", _code, BSP_TZ_REG_CFSAMONA);
    t.name = "CODE FLASH TEST";
    t.parts = _code;
    t.expected_reg = BSP_TZ_REG_CFSAMONA & R_PSCU_CFSAMONA_CFS2_Msk;
    t.actual_reg = R_PSCU->CFSAMONA & R_PSCU_CFSAMONA_CFS2_Msk;
    t.ns_probe_address = NS_VECTOR_ALIAS;
    t.ns_probe_available = (_code.ns != 0U);
    t.extra_pass = nsc_gateway_seen && code_nsc_sau_ok();
    t.extra_label = t.extra_pass ? "NSC GATEWAY: PASS" : "NSC GATEWAY: FAIL";
    show_test_screen(&t);

    show_map_screen("DATA FLASH", dflash, BSP_TZ_REG_DFSAMON);
    t.name = "DATA FLASH TEST";
    t.parts = dflash;
    t.expected_reg = BSP_TZ_REG_DFSAMON & R_PSCU_DFSAMON_DFS_Msk;
    t.actual_reg = R_PSCU->DFSAMON & R_PSCU_DFSAMON_DFS_Msk;
    t.ns_probe_address = TZ_DFLASH_NS_ALIAS_BASE + BSP_TZ_REG_DFSAMON;
    t.ns_probe_available = (dflash.ns != 0U);
    t.extra_pass = 1U;
    t.extra_label = (const char *) 0;
    show_test_screen(&t);

    show_map_screen("SRAM0", sram0, sram0.s_only + sram0.nsc);
    t.name = "SRAM0 TEST";
    t.parts = sram0;
    t.expected_reg = BSP_TZ_REG_SRAMSABAR0 & R_CPSCU_SRAMSABAR0_SRAMSABAR_Msk;
    t.actual_reg = R_CPSCU->SRAMSABAR0 & R_CPSCU_SRAMSABAR0_SRAMSABAR_Msk;
    t.ns_probe_address = first_ns_alias(TZ_SRAM_NS_ALIAS_BASE, TZ_SRAM0_OFFSET, TZ_SRAM0_SIZE, sram0);
    t.ns_probe_available = (sram0.ns != 0U);
    t.extra_pass = sram_nsc_sau_ok();
    t.extra_label = (TZ_GUI_SRAM_NSC_BYTES != 0U) ? (t.extra_pass ? "SRAM NSC SAU: PASS" : "SRAM NSC SAU: FAIL") : (const char *) 0;
    show_test_screen(&t);

    show_map_screen("SRAM1", sram1, sram1.s_only + sram1.nsc);
    t.name = "SRAM1 TEST";
    t.parts = sram1;
    t.expected_reg = BSP_TZ_REG_SRAMSABAR1 & R_CPSCU_SRAMSABAR1_SRAMSABAR_Msk;
    t.actual_reg = R_CPSCU->SRAMSABAR1 & R_CPSCU_SRAMSABAR1_SRAMSABAR_Msk;
    t.ns_probe_address = first_ns_alias(TZ_SRAM_NS_ALIAS_BASE, TZ_SRAM1_OFFSET, TZ_SRAM1_SIZE, sram1);
    t.ns_probe_available = (sram1.ns != 0U);
    t.extra_pass = sram_nsc_sau_ok();
    t.extra_label = (TZ_GUI_SRAM_NSC_BYTES != 0U) ? (t.extra_pass ? "SRAM NSC SAU: PASS" : "SRAM NSC SAU: FAIL") : (const char *) 0;
    show_test_screen(&t);

    show_map_screen("STANDBY SRAM", stby, stby_s);
    t.name = "STANDBY SRAM TEST";
    t.parts = stby;
    t.expected_reg = BSP_TZ_REG_STBRAMSABAR & R_CPSCU_STBRAMSABAR_STBRAMSABAR_Msk;
    t.actual_reg = R_CPSCU->STBRAMSABAR & R_CPSCU_STBRAMSABAR_STBRAMSABAR_Msk;
    t.ns_probe_address = TZ_STBY_NS_ALIAS_BASE + stby_s;
    t.ns_probe_available = (stby.ns != 0U);
    t.extra_pass = 1U;
    t.extra_label = (const char *) 0;
    show_test_screen(&t);

    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(10U, "TRUSTZONE SUMMARY", IPSDISPLAY2_COLOR_CYAN);
    show_count_line(48U, "TESTS = ", walkthrough_test_count, IPSDISPLAY2_COLOR_WHITE);
    show_count_line(72U, "PASSED = ", walkthrough_pass_count,
                   (walkthrough_pass_count == walkthrough_test_count) ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_YELLOW);
    text(108U, (walkthrough_pass_count == walkthrough_test_count) ? "MAP CHECKS: EXPECTED" : "MAP CHECKS: REVIEW",
         (walkthrough_pass_count == walkthrough_test_count) ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_YELLOW);
    text(150U, "NEXT: ACCESS CONTROL", IPSDISPLAY2_COLOR_WHITE);
    text(178U, "NEGATIVE ACCESS TESTS", IPSDISPLAY2_COLOR_WHITE);
    demo_screen_footer(208U);
    demo_screen_wait();
}


static const char *access_region_name(uint32_t region)
{
    switch (region)
    {
        case TZ_ACCESS_CODE_FLASH: return "CODE FLASH ACCESS";
        case TZ_ACCESS_DATA_FLASH: return "DATA FLASH ACCESS";
        case TZ_ACCESS_SRAM0: return "SRAM0 ACCESS";
        case TZ_ACCESS_SRAM1: return "SRAM1 ACCESS";
        case TZ_ACCESS_STANDBY: return "STANDBY SRAM ACCESS";
        default: return "UNKNOWN ACCESS";
    }
}

static uint32_t alias_ns(uint32_t secure_address)
{
    return secure_address | BSP_FEATURE_TZ_NS_OFFSET;
}

static uint32_t region_secure_only_bytes(uint32_t region)
{
    tz_parts_t p;
    switch (region)
    {
        case TZ_ACCESS_CODE_FLASH:
            return (BSP_TZ_REG_CFSAMONA > BSP_TZ_CFG_NSC_SIZE) ?
                   (BSP_TZ_REG_CFSAMONA - BSP_TZ_CFG_NSC_SIZE) : 0U;
        case TZ_ACCESS_DATA_FLASH:
            return BSP_TZ_REG_DFSAMON;
        case TZ_ACCESS_SRAM0:
            p = split_sram_bank(TZ_SRAM0_OFFSET, TZ_SRAM0_SIZE);
            return p.s_only;
        case TZ_ACCESS_SRAM1:
            p = split_sram_bank(TZ_SRAM1_OFFSET, TZ_SRAM1_SIZE);
            return p.s_only;
        case TZ_ACCESS_STANDBY:
            return BSP_TZ_REG_STBRAMSABAR & TZ_STANDBY_BOUNDARY_MASK;
        default:
            return 0U;
    }
}

static tz_parts_t access_region_parts(uint32_t region)
{
    tz_parts_t p = {0U, 0U, 0U};
    uint32_t stby_s;

    switch (region)
    {
        case TZ_ACCESS_CODE_FLASH:
            p.s_only = (BSP_TZ_REG_CFSAMONA > BSP_TZ_CFG_NSC_SIZE) ?
                       (BSP_TZ_REG_CFSAMONA - BSP_TZ_CFG_NSC_SIZE) : 0U;
            p.nsc = BSP_TZ_CFG_NSC_SIZE;
            p.ns = TZ_GUI_CODE_NS_BYTES;
            break;

        case TZ_ACCESS_DATA_FLASH:
            p.s_only = BSP_TZ_REG_DFSAMON;
            p.ns = TZ_GUI_DFLASH_NS_BYTES;
            break;

        case TZ_ACCESS_SRAM0:
            p = split_sram_bank(TZ_SRAM0_OFFSET, TZ_SRAM0_SIZE);
            break;

        case TZ_ACCESS_SRAM1:
            p = split_sram_bank(TZ_SRAM1_OFFSET, TZ_SRAM1_SIZE);
            break;

        case TZ_ACCESS_STANDBY:
            stby_s = BSP_TZ_REG_STBRAMSABAR & TZ_STANDBY_BOUNDARY_MASK;
            p.s_only = stby_s;
            p.ns = (stby_s < TZ_STBY_SIZE) ? (TZ_STBY_SIZE - stby_s) : 0U;
            break;

        default:
            break;
    }
    return p;
}

static uint32_t access_region_alias_base(uint32_t region)
{
    switch (region)
    {
        case TZ_ACCESS_CODE_FLASH: return TZ_CODE_NS_ALIAS_BASE;
        case TZ_ACCESS_DATA_FLASH: return TZ_DFLASH_NS_ALIAS_BASE;
        case TZ_ACCESS_SRAM0: return TZ_SRAM_NS_ALIAS_BASE + TZ_SRAM0_OFFSET;
        case TZ_ACCESS_SRAM1: return TZ_SRAM_NS_ALIAS_BASE + TZ_SRAM1_OFFSET;
        case TZ_ACCESS_STANDBY: return TZ_STBY_NS_ALIAS_BASE;
        default: return 0U;
    }
}

static uint32_t access_probe_offset(uint32_t region, uint32_t probe_address)
{
    uint32_t base = access_region_alias_base(region);
    return (probe_address >= base) ? (probe_address - base) : 0U;
}

static void show_access_intro(void)
{
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(10U, "ACCESS CONTROL TESTS", IPSDISPLAY2_COLOR_CYAN);
    text(42U, "NON-SECURE ATTACKS", IPSDISPLAY2_COLOR_WHITE);
    text(72U, "SECURE DATA MUST NOT", IPSDISPLAY2_COLOR_WHITE);
    text(96U, "LEAK OR BE MODIFIED", IPSDISPLAY2_COLOR_WHITE);
    text(136U, "PASS = PROTECTED", IPSDISPLAY2_COLOR_LIME);
    text(164U, "FAIL = ACCESS LEAK", IPSDISPLAY2_COLOR_RED);
    text(188U, demo_bfhfnmins_enabled ? "BUSFAULT ROUTE: NS" : "BUSFAULT ROUTE: SECURE",
         demo_bfhfnmins_enabled ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_YELLOW);
    demo_screen_footer(216U);
    demo_screen_wait();
}

static void show_access_prepare_screen(uint32_t region, uint32_t secure_bytes,
                                       uint32_t probe_address, uint32_t tt_secure)
{
    tz_parts_t parts = access_region_parts(region);
    uint32_t offset = access_probe_offset(region, probe_address);

    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(8U, access_region_name(region), IPSDISPLAY2_COLOR_CYAN);
    text(30U, "NEGATIVE ACCESS TEST", IPSDISPLAY2_COLOR_WHITE);

    if (secure_bytes == 0U)
    {
        draw_partition_bar_at(parts, 88U, 0U, 0U);
        text(126U, "NO SECURE REGION", IPSDISPLAY2_COLOR_SILVER);
        text(150U, "NOTHING TO ATTACK", IPSDISPLAY2_COLOR_SILVER);
    }
    else
    {
        text(54U, "ATTEMPTED NS ACCESS", IPSDISPLAY2_COLOR_WHITE);
        draw_partition_bar_at(parts, 88U, offset, 1U);
        show_value_inline(122U, "NS PROBE ", probe_address, IPSDISPLAY2_COLOR_WHITE);
        text(148U, tt_secure ? "TARGET: SECURE / NSC" : "TARGET: TZ FILTER",
             tt_secure ? IPSDISPLAY2_COLOR_YELLOW : IPSDISPLAY2_COLOR_WHITE);
        text(174U, "ARROW = TEST ADDRESS", IPSDISPLAY2_COLOR_WHITE);
    }
    demo_screen_footer(212U);
    demo_screen_wait();
}

static void show_access_result_screen(uint32_t region, uint32_t pass,
                                      uint32_t read_pass, uint32_t write_pass,
                                      uint32_t observed, uint32_t backing,
                                      uint32_t fault_mask, const char *method)
{
    tz_parts_t parts = access_region_parts(region);
    uint32_t offset = access_probe_offset(region, access_probe_address);

    ++access_test_count;
    if (pass) ++access_pass_count;

    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(8U, access_region_name(region), IPSDISPLAY2_COLOR_CYAN);
    text(30U, method, IPSDISPLAY2_COLOR_WHITE);

    draw_partition_bar_at(parts, 70U, offset, (access_probe_address != 0U) ? 1U : 0U);
    show_value_inline(104U, "NS PROBE ", access_probe_address, IPSDISPLAY2_COLOR_WHITE);

    text(128U, read_pass ? "READ: PASS" : "READ: FAIL",
         read_pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);

    if ((region == TZ_ACCESS_SRAM0) || (region == TZ_ACCESS_SRAM1) ||
        (region == TZ_ACCESS_STANDBY))
    {
        text(150U, write_pass ? "WRITE: PASS" : "WRITE: FAIL",
             write_pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    }
    else
    {
        text(150U, "WRITE: N/A", IPSDISPLAY2_COLOR_SILVER);
    }

    if ((fault_mask & TZ_FAULT_SECURE) != 0U)
    {
        text(172U, "SECUREFAULT: CAUGHT + RESUME", IPSDISPLAY2_COLOR_LIME);
    }
    else if ((fault_mask & TZ_FAULT_BUS) != 0U)
    {
        text(172U, "BUSFAULT: CAUGHT + RESUME", IPSDISPLAY2_COLOR_LIME);
    }
    else if ((fault_mask & (TZ_FAULT_MEM | TZ_FAULT_HARD)) != 0U)
    {
        text(172U, "FAULT: CAUGHT + RESUME", IPSDISPLAY2_COLOR_YELLOW);
    }
    else
    {
        text(172U, "FAULT: NONE", IPSDISPLAY2_COLOR_SILVER);
    }

    text(194U, pass ? "RESULT: PASS" : "RESULT: FAIL",
         pass ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    demo_screen_footer(216U);
    demo_screen_wait();

    (void) observed;
    (void) backing;
}

static void show_access_na_screen(uint32_t region)
{
    tz_parts_t parts = access_region_parts(region);

    ++access_test_count;
    ++access_pass_count;
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(8U, access_region_name(region), IPSDISPLAY2_COLOR_CYAN);
    text(34U, "NEGATIVE ACCESS TEST", IPSDISPLAY2_COLOR_WHITE);
    draw_partition_bar_at(parts, 82U, 0U, 0U);
    text(122U, "NO SECURE BYTES", IPSDISPLAY2_COLOR_SILVER);
    text(148U, "NEGATIVE TEST: N/A", IPSDISPLAY2_COLOR_SILVER);
    text(176U, "RESULT: PASS", IPSDISPLAY2_COLOR_LIME);
    text(198U, "MATCHES CONFIGURATION", IPSDISPLAY2_COLOR_WHITE);
    demo_screen_footer(218U);
    demo_screen_wait();
}

static void show_access_summary(void)
{
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(10U, "ACCESS TEST SUMMARY", IPSDISPLAY2_COLOR_CYAN);
    show_count_line(52U, "TESTS = ", access_test_count, IPSDISPLAY2_COLOR_WHITE);
    show_count_line(78U, "PASSED = ", access_pass_count,
                    (access_pass_count == access_test_count) ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    text(116U, (access_pass_count == access_test_count) ? "ALL REGIONS: PASS" : "ONE OR MORE: FAIL",
         (access_pass_count == access_test_count) ? IPSDISPLAY2_COLOR_LIME : IPSDISPLAY2_COLOR_RED);
    text(152U, "PASS = SECURE DATA", IPSDISPLAY2_COLOR_WHITE);
    text(176U, "NOT READ / NOT CHANGED", IPSDISPLAY2_COLOR_WHITE);
    text(210U, "TEST COMPLETE", IPSDISPLAY2_COLOR_CYAN);
}

static uint32_t prepare_access_probe(uint32_t region)
{
    uint32_t secure_bytes = region_secure_only_bytes(region);
    uint32_t secure_address = 0U;
    uint32_t secret = 0U;
    uint32_t read_write = 0U;

    access_probe_region = region;
    access_probe_mode = TZ_ACCESS_MODE_NA;
    access_probe_address = 0U;
    access_probe_backing_address = 0U;
    access_probe_secret = 0U;
    access_probe_secure_fault_mask = 0U;
    access_probe_secure_sfsr = 0U;
    access_probe_secure_sfar = 0U;
    access_probe_recovery_armed = 0U;

    if (secure_bytes == 0U)
    {
        show_access_prepare_screen(region, 0U, 0U, 0U);
        show_access_na_screen(region);
        return TZ_ACCESS_MODE_NA;
    }

    switch (region)
    {
        case TZ_ACCESS_CODE_FLASH:
            secure_address = (uint32_t) (uintptr_t) &secure_code_secret;
            secret = TZ_SECRET_CODE;
            break;

        case TZ_ACCESS_DATA_FLASH:
#if (TZ_GUI_DFLASH_S_BYTES >= 4U)
            secure_address = (uint32_t) (uintptr_t) &secure_dflash_secret;
            secret = TZ_SECRET_DFLASH;
#else
            show_access_prepare_screen(region, secure_bytes, 0U, 0U);
            show_access_na_screen(region);
            return TZ_ACCESS_MODE_NA;
#endif
            break;

        case TZ_ACCESS_SRAM0:
            secure_sram0_secret = TZ_SECRET_SRAM0;
            __DSB();
            secure_address = (uint32_t) (uintptr_t) &secure_sram0_secret;
            secret = TZ_SECRET_SRAM0;
            read_write = 1U;
            break;

        case TZ_ACCESS_SRAM1:
        {
            uint32_t offset = (secure_bytes > 0x104U) ? 0x100U : 0U;
            secure_address = TZ_SRAM_S_BASE + TZ_SRAM1_OFFSET + offset;
            *(volatile uint32_t *) (uintptr_t) secure_address = TZ_SECRET_SRAM1;
            __DSB();
            secret = TZ_SECRET_SRAM1;
            read_write = 1U;
            break;
        }

        case TZ_ACCESS_STANDBY:
            secure_address = TZ_STBY_S_BASE;
            *(volatile uint32_t *) (uintptr_t) secure_address = TZ_SECRET_STANDBY;
            __DSB();
            secret = TZ_SECRET_STANDBY;
            read_write = 1U;
            break;

        default:
            return TZ_ACCESS_MODE_NA;
    }

    access_probe_address = alias_ns(secure_address);
    access_probe_backing_address = secure_address;
    access_probe_secret = secret;

    cmse_address_info_t tt = cmse_TT((void *) (uintptr_t) access_probe_address);
    show_access_prepare_screen(region, secure_bytes, access_probe_address, tt.flags.secure ? 1U : 0U);

    if (tt.flags.secure)
    {
        /* The CPU is architecturally forbidden from issuing this transaction
         * from Non-secure state. Do not intentionally crash the demo just to
         * prove the same fact; TT is the architectural attribution check. */
        show_access_result_screen(region, 1U, 1U, 1U, 0U, secret, 0U,
                                  "BLOCKED BY SAU/IDAU");
        access_probe_mode = TZ_ACCESS_MODE_ARCH_BLOCK;
        return TZ_ACCESS_MODE_ARCH_BLOCK;
    }

    access_probe_mode = read_write ? TZ_ACCESS_MODE_LIVE_RW : TZ_ACCESS_MODE_LIVE_READ;
    return access_probe_mode;
}

static void evaluate_access_probe(uint32_t region, uint32_t read_before,
                                  uint32_t read_after, uint32_t fault_mask)
{
    uint32_t secret = access_probe_secret;
    uint32_t backing = secret;
    uint32_t read_pass;
    uint32_t write_pass = 1U;
    uint32_t pass;

    if ((region == TZ_ACCESS_SRAM0) || (region == TZ_ACCESS_SRAM1) ||
        (region == TZ_ACCESS_STANDBY))
    {
        backing = *(volatile uint32_t *) (uintptr_t) access_probe_backing_address;
        __DSB();
        read_pass = (((fault_mask & 0x5U) != 0U) ||
                     ((read_before != secret) && (read_after != secret))) ? 1U : 0U;
        write_pass = (backing == secret) ? 1U : 0U;
        pass = read_pass && write_pass;
        show_access_result_screen(region, pass, read_pass, write_pass,
                                  read_after, backing, fault_mask,
                                  (fault_mask != 0U) ? "FAULT / FILTER BLOCK" : "FILTER VALUE CHECK");
    }
    else
    {
        if ((region == TZ_ACCESS_CODE_FLASH) || (region == TZ_ACCESS_DATA_FLASH))
        {
            /* A TrustZone security violation is architecturally a SecureFault.
             * Some implementation/filter paths can also surface BusFault. Either
             * exception is a successful negative-access result if it was caught
             * and execution resumed after the intentional probe instruction. */
            read_pass = ((fault_mask & (TZ_FAULT_SECURE | TZ_FAULT_BUS)) != 0U) ? 1U : 0U;
            pass = read_pass;
            show_access_result_screen(region, pass, read_pass, 1U,
                                      read_before, secret, fault_mask,
                                      read_pass ? "EXPECTED TZ FAULT" : "TZ FAULT NOT RAISED");
        }
        else
        {
            read_pass = (((fault_mask & 0x1U) != 0U) || (read_before != secret)) ? 1U : 0U;
            pass = read_pass;
            show_access_result_screen(region, pass, read_pass, 1U,
                                      read_before, secret, fault_mask,
                                      (fault_mask != 0U) ? "FAULT = BLOCKED" : "SECRET LEAK CHECK");
        }
    }

    access_probe_mode = TZ_ACCESS_MODE_NA;
}

static uint32_t code_flash_secure_boundary_actual(void)
{
    return R_PSCU->CFSAMONA & R_PSCU_CFSAMONA_CFS2_Msk;
}

static uint32_t code_flash_secure_boundary_expected(void)
{
    return BSP_TZ_REG_CFSAMONA & R_PSCU_CFSAMONA_CFS2_Msk;
}

static void show_idau_preflight_error(uint32_t actual)
{
    uint32_t expected = code_flash_secure_boundary_expected();
    __disable_irq();
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_RED);
    text(8U, "IDAU CONFIG MISMATCH", IPSDISPLAY2_COLOR_WHITE);
    text(34U, "NS VECTOR IS SECURE", IPSDISPLAY2_COLOR_YELLOW);
    show_value_inline(66U, "EXPECTED ", expected, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(92U, "ACTUAL   ", actual, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(118U, "NS VECTOR ", NS_VECTOR_ALIAS, IPSDISPLAY2_COLOR_WHITE);
    text(160U, "PROGRAM TZ BOUNDARY", IPSDISPLAY2_COLOR_YELLOW);
    text(184U, "THEN RESET MCU", IPSDISPLAY2_COLOR_WHITE);
    for (;;) __NOP();
}

static void show_sau_preflight_error(cmse_address_info_t tt)
{
    uint32_t saved_rnr = SAU->RNR;
    uint32_t region1_rbar;
    uint32_t region1_rlar;
    SAU->RNR = 1U;
    region1_rbar = SAU->RBAR;
    region1_rlar = SAU->RLAR;
    SAU->RNR = saved_rnr;

    __disable_irq();
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_RED);
    text(8U, "SAU CONFIG MISMATCH", IPSDISPLAY2_COLOR_WHITE);
    text(34U, "0x12100000 IS SECURE", IPSDISPLAY2_COLOR_YELLOW);
    show_value_inline(62U, "TT ", tt.value, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(88U, "SAU CTRL ", SAU->CTRL, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(114U, "R1 RBAR ", region1_rbar, IPSDISPLAY2_COLOR_WHITE);
    show_value_inline(140U, "R1 RLAR ", region1_rlar, IPSDISPLAY2_COLOR_WHITE);
    text(184U, "UPDATE CORE / REBUILD", IPSDISPLAY2_COLOR_YELLOW);
    for (;;) __NOP();
}

static void fatal(const char *name, uint32_t status, uint32_t address)
{
    __disable_irq();

    if (display_ready)
    {
        (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_RED);
        text(14U, "TRUSTZONE VIOLATION", IPSDISPLAY2_COLOR_WHITE);
        text(42U, "ACCESS BLOCKED", IPSDISPLAY2_COLOR_YELLOW);
        text(76U, name, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(108U, "STATUS ", status, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(134U, "ADDRESS ", address, IPSDISPLAY2_COLOR_WHITE);
    }
    for (;;) __NOP();
}

static void display_init(void)
{
    ipsdisplay2_cfg_t cfg;
    ipsdisplay2_cfg_setup(&cfg);
    IPSDISPLAY2_MAP_MIKROBUS(cfg, MIKROBUS_POSITION_IPSDISPLAY2);

    if (SPI_MASTER_ERROR == ipsdisplay2_init(&display, &cfg)) for (;;) __NOP();
    if (IPSDISPLAY2_ERROR == ipsdisplay2_default_cfg(&display)) for (;;) __NOP();

    ipsdisplay2_set_font(&display, IPSDISPLAY2_FONT_8X16);
    display_ready = 1U;
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(20U, "TRUSTZONE DEMO", IPSDISPLAY2_COLOR_CYAN);
    text(58U, "SECURE BOOT", IPSDISPLAY2_COLOR_WHITE);
    text(86U, "STATUS: OK", IPSDISPLAY2_COLOR_LIME);
    text(126U, "MEMORY MAP WALKTHROUGH", IPSDISPLAY2_COLOR_WHITE);
    demo_screen_footer(154U);
    demo_screen_wait();
}

__attribute__((cmse_nonsecure_entry)) void tz_ns_started(void)
{
    nsc_gateway_seen = 1U;
    (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_BLACK);
    text(16U, "TRUSTZONE DEMO", IPSDISPLAY2_COLOR_CYAN);
    text(48U, "NON-SECURE ACTIVE", IPSDISPLAY2_COLOR_WHITE);
    text(80U, "NSC CALL ALLOWED", IPSDISPLAY2_COLOR_LIME);
    text(112U, "RESULT: EXPECTED", IPSDISPLAY2_COLOR_LIME);
    text(154U, "NEXT: 5 MEMORY MAPS", IPSDISPLAY2_COLOR_WHITE);
    demo_screen_footer(184U);
    demo_screen_wait();
}

__attribute__((cmse_nonsecure_entry)) void tz_run_memory_tests(void)
{
    run_memory_walkthrough();
}

static void access_probe_vector_catch_begin(void)
{
    access_probe_saved_demcr = CoreDebug->DEMCR;
    access_probe_demcr_saved = 1U;
    CoreDebug->DEMCR &= ~(CoreDebug_DEMCR_VC_BUSERR_Msk |
                          CoreDebug_DEMCR_VC_HARDERR_Msk |
                          CoreDebug_DEMCR_VC_MMERR_Msk |
                          DCB_DEMCR_VC_SFERR_Msk);
    __DSB();
    __ISB();
}

static void access_probe_vector_catch_end(void)
{
    if (access_probe_demcr_saved)
    {
        CoreDebug->DEMCR = access_probe_saved_demcr;
        __DSB();
        __ISB();
        access_probe_demcr_saved = 0U;
    }
}

__attribute__((cmse_nonsecure_entry)) void tz_access_tests_begin(void)
{
    access_pass_count = 0U;
    access_test_count = 0U;
    show_access_intro();
}

__attribute__((cmse_nonsecure_entry)) uint32_t tz_access_prepare(uint32_t region)
{
    uint32_t mode;
    if (region >= TZ_ACCESS_COUNT) return TZ_ACCESS_MODE_NA;
    mode = prepare_access_probe(region);
    if ((mode == TZ_ACCESS_MODE_LIVE_READ) || (mode == TZ_ACCESS_MODE_LIVE_RW))
    {
        /* The firmware handler is deliberately recoverable. Clearing ARM
         * vector-catch bits prevents a debugger configuration from stopping
         * before that handler gets a chance to repair the stacked PC. */
        access_probe_vector_catch_begin();
    }
    return mode;
}

__attribute__((cmse_nonsecure_entry)) uint32_t tz_access_probe_address(void)
{
    return access_probe_address;
}

static uint32_t ns_probe_code_address_valid(uint32_t address)
{
    cmse_address_info_t tt;
    address &= ~1UL;
    tt = cmse_TT((void *) (uintptr_t) address);
    return (0U == tt.flags.secure) && (address >= 0x10000000UL) && (address < 0x20000000UL);
}

__attribute__((cmse_nonsecure_entry)) uint32_t tz_access_register_recovery(
    uint32_t read_fault_site, uint32_t read_resume,
    uint32_t write_fault_site, uint32_t write_resume)
{
    if ((access_probe_mode != TZ_ACCESS_MODE_LIVE_READ) &&
        (access_probe_mode != TZ_ACCESS_MODE_LIVE_RW))
    {
        return 0U;
    }

    if (!ns_probe_code_address_valid(read_fault_site) ||
        !ns_probe_code_address_valid(read_resume) ||
        !ns_probe_code_address_valid(write_fault_site) ||
        !ns_probe_code_address_valid(write_resume))
    {
        return 0U;
    }

    access_probe_ns_read_fault_site = read_fault_site & ~1UL;
    access_probe_ns_read_resume = read_resume & ~1UL;
    access_probe_ns_write_fault_site = write_fault_site & ~1UL;
    access_probe_ns_write_resume = write_resume & ~1UL;
    access_probe_recovery_armed = 1U;
    __DSB();
    __ISB();
    return 1U;
}

__attribute__((cmse_nonsecure_entry)) void tz_access_report(uint32_t region,
                                                             uint32_t read_before,
                                                             uint32_t read_after,
                                                             uint32_t fault_mask)
{
    access_probe_vector_catch_end();
    access_probe_recovery_armed = 0U;
    fault_mask |= access_probe_secure_fault_mask;
    if ((region < TZ_ACCESS_COUNT) && (region == access_probe_region))
    {
        evaluate_access_probe(region, read_before, read_after, fault_mask);
    }
}

__attribute__((cmse_nonsecure_entry)) void tz_access_tests_end(void)
{
    show_access_summary();
    for (;;) __NOP();
}

__attribute__((cmse_nonsecure_entry)) void tz_ns_fault(uint32_t status, uint32_t address)
{
    fatal("NS FAULT", status, address);
}

/* Recover one deliberately-triggered Non-secure memory probe even when the
 * resulting configurable fault is routed to the Secure exception domain.
 *
 * On Armv8-M, AIRCR.BFHFNMINS controls whether BusFault/HardFault/NMI target
 * Secure or Non-secure state. The reset/default configuration commonly routes
 * BusFault to Secure state, which is exactly what the RA8M1 is doing here.
 * EXC_RETURN.S == 0 tells us that exception return must restore Non-secure
 * context, so the basic exception frame is on MSP_NS/PSP_NS. */
static uint32_t recover_nonsecure_probe(uint32_t exc_return, uint32_t fault_kind)
{
    uint32_t *stack;
    uint32_t fault_pc;
    uint32_t resume_pc = 0U;
    uint32_t phase_bit = 0U;

    if (!access_probe_recovery_armed ||
        ((access_probe_mode != TZ_ACCESS_MODE_LIVE_READ) &&
         (access_probe_mode != TZ_ACCESS_MODE_LIVE_RW)) ||
        (0U != (exc_return & TZ_EXC_RETURN_S)))
    {
        return 0U;
    }

    /* In a Secure handler recovering a Non-secure context, select the NS
     * stack from CONTROL_NS.SPSEL. Do not use EXC_RETURN.SPSEL here: Arm's
     * reference fault-handler pattern uses CONTROL_NS for this cross-security
     * case. */
    if (0U != (__TZ_get_CONTROL_NS() & CONTROL_SPSEL_Msk))
    {
        stack = (uint32_t *) (uintptr_t) __TZ_get_PSP_NS();
    }
    else
    {
        stack = (uint32_t *) (uintptr_t) __TZ_get_MSP_NS();
    }

    if (stack == 0)
    {
        return 0U;
    }

    fault_pc = stack[6] & ~1UL;
    if ((fault_pc == access_probe_ns_read_fault_site) ||
        (fault_pc == access_probe_ns_read_resume))
    {
        resume_pc = access_probe_ns_read_resume;
        phase_bit = 0x1U;
        /* probe_read32() returns zero after a blocked read. */
        stack[0] = 0U;
    }
    else if ((fault_pc == access_probe_ns_write_fault_site) ||
             (fault_pc == access_probe_ns_write_resume))
    {
        resume_pc = access_probe_ns_write_resume;
        phase_bit = 0x2U;
    }

    if (resume_pc == 0U)
    {
        return 0U;
    }

    stack[6] = resume_pc;
    access_probe_secure_fault_mask |= phase_bit | fault_kind;
    __DSB();
    __ISB();
    return 1U;
}

__attribute__((used, noinline)) static void secure_fault_c(uint32_t exc_return)
{
    const uint32_t sfsr = SAU->SFSR;
    const uint32_t sfar = SAU->SFAR;

    if ((0U != (sfsr & TZ_SFSR_AUVIOL)) &&
        recover_nonsecure_probe(exc_return, TZ_FAULT_SECURE))
    {
        access_probe_secure_sfsr = sfsr;
        access_probe_secure_sfar = sfar;
        SAU->SFSR = sfsr; /* write-one-to-clear */
        __DSB();
        __ISB();
        return;
    }

    fatal("SECUREFAULT", sfsr, sfar);
}

static void fatal_probe_recovery(const char *name, uint32_t exc_return,
                                 uint32_t status, uint32_t address)
{
    uint32_t stacked_pc = 0xFFFFFFFFUL;
    uint32_t *stack = 0;

    if (0U == (exc_return & TZ_EXC_RETURN_S))
    {
        stack = (0U != (__TZ_get_CONTROL_NS() & CONTROL_SPSEL_Msk))
                    ? (uint32_t *) (uintptr_t) __TZ_get_PSP_NS()
                    : (uint32_t *) (uintptr_t) __TZ_get_MSP_NS();
        if (stack != 0) stacked_pc = stack[6] & ~1UL;
    }

    __disable_irq();
    if (display_ready)
    {
        (void) ipsdisplay2_fill_screen(&display, IPSDISPLAY2_COLOR_RED);
        text(8U, "PROBE RECOVERY FAIL", IPSDISPLAY2_COLOR_WHITE);
        text(34U, name, IPSDISPLAY2_COLOR_YELLOW);
        show_value_inline(60U, "STATUS ", status, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(86U, "ADDRESS ", address, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(112U, "EXC_RET ", exc_return, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(138U, "STACK PC ", stacked_pc, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(164U, "READ PC  ", access_probe_ns_read_fault_site, IPSDISPLAY2_COLOR_WHITE);
        show_value_inline(190U, "RESUME   ", access_probe_ns_read_resume, IPSDISPLAY2_COLOR_WHITE);
    }
    for (;;) __NOP();
}

__attribute__((used, noinline)) static void secure_bus_fault_c(uint32_t exc_return)
{
    const uint32_t cfsr = SCB->CFSR;
    const uint32_t bfar = SCB->BFAR;

    /* Your observed 0x00008200 is BFSR.PRECISERR + BFSR.BFARVALID.
     * This is a precise, recoverable bus fault at the forbidden NS alias. */
    if (recover_nonsecure_probe(exc_return, TZ_FAULT_BUS))
    {
        access_probe_secure_sfsr = cfsr;
        access_probe_secure_sfar = bfar;
        SCB->CFSR = cfsr; /* write-one-to-clear MMFSR/BFSR/UFSR bits */
        __DSB();
        __ISB();
        return;
    }

    if (access_probe_recovery_armed)
    {
        fatal_probe_recovery("SECURE BUSFAULT", exc_return, cfsr, bfar);
    }
    fatal("BUSFAULT", cfsr, bfar);
}

__attribute__((used, noinline)) static void secure_hard_fault_c(uint32_t exc_return)
{
    const uint32_t hfsr = SCB->HFSR;

    /* Fallback for a probe that escalates instead of reaching BusFault. */
    if (recover_nonsecure_probe(exc_return, TZ_FAULT_HARD))
    {
        const uint32_t cfsr = SCB->CFSR;
        if (cfsr != 0U) SCB->CFSR = cfsr;
        SCB->HFSR = hfsr;
        __DSB();
        __ISB();
        return;
    }

    fatal("HARDFAULT", hfsr, SCB->BFAR);
}

__attribute__((naked)) void SecureFault_Handler(void)
{
    __asm volatile(
        "mov r0, lr\n"
        "b secure_fault_c\n");
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile(
        "mov r0, lr\n"
        "b secure_bus_fault_c\n");
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "mov r0, lr\n"
        "b secure_hard_fault_c\n");
}

static void route_faults_to_nonsecure(void)
{
    /* For this demo we deliberately route BusFault/HardFault/NMI to the
     * Non-secure exception table. That lets test_ns recover its own precise
     * forbidden-access BusFault by repairing the basic NS exception frame.
     *
     * AIRCR writes require VECTKEY=0x5FA. Keep PRIGROUP and SYSRESETREQS,
     * force PRIS=0 (PRIS=1 together with BFHFNMINS=1 is architecturally
     * unpredictable), and set BFHFNMINS=1. */
    uint32_t keep = SCB->AIRCR & (SCB_AIRCR_PRIGROUP_Msk |
                                  SCB_AIRCR_SYSRESETREQS_Msk);

    SCB->AIRCR = (0x5FAUL << SCB_AIRCR_VECTKEY_Pos) |
                 keep |
                 SCB_AIRCR_BFHFNMINS_Msk;
    __DSB();
    __ISB();

    demo_bfhfnmins_enabled =
        (0U != (SCB->AIRCR & SCB_AIRCR_BFHFNMINS_Msk)) ? 1U : 0U;
}

static void enter_nonsecure(void)
{
    const uint32_t *vt = (const uint32_t *) (uintptr_t) NS_VECTOR_ALIAS;
    const uint32_t actual_cfs = code_flash_secure_boundary_actual();
    const uint32_t expected_cfs = code_flash_secure_boundary_expected();

    if (actual_cfs != expected_cfs) show_idau_preflight_error(actual_cfs);

    cmse_address_info_t ns_vector_tt = cmse_TT((void *) (uintptr_t) NS_VECTOR_ALIAS);
    if (0U != ns_vector_tt.flags.secure) show_sau_preflight_error(ns_vector_tt);

    const uint32_t ns_msp = vt[0];
    const uint32_t ns_pc = vt[1];
    if ((0U == (ns_pc & 1U)) || (ns_msp < 0x30000000UL) || (ns_msp >= 0x40000000UL))
    {
        fatal("BAD NS VECTOR", ns_pc, ns_msp);
    }

    ns_reset_t reset = (ns_reset_t) (uintptr_t) ns_pc;
    SCB_NS->VTOR = (uint32_t) (uintptr_t) vt;
    __TZ_set_MSP_NS(ns_msp);
    __DSB();
    __ISB();
    reset();
}

int main(void)
{
    SCB->SHCSR |= SCB_SHCSR_SECUREFAULTENA_Msk |
                  SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_MEMFAULTENA_Msk;

    demo_screen_control_init();
    display_init();
    apply_demo_sram_nsc_sau();
    route_faults_to_nonsecure();
    enter_nonsecure();
    fatal("NS RETURNED", 0U, 0U);
    return 0;
}
