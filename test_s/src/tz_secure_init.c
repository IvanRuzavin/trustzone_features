/* ===========================================================================
 * tz_secure_init.c - set TrustZone up and start the Non-secure program
 *
 * The RA8M1 core already does part of this in its start-up code; the other
 * RA cores do not (yet). Everything here is safe to run twice, so the demo
 * works on every family. tz_demo_status.core_tz_init records who did it.
 * ======================================================================== */
#include <arm_cmse.h>
#include "mcu.h"
#include "tz_secure_init.h"
#include "tz_family.h"
#include "tz_regions.h"
#include "tz_status.h"
#include "tz_help.h"
#include "tz_faults.h"

/* ---------------------------------------------------------------------------
 * Raw SAU access. CMSIS only defines SAU when the part has SAU regions
 * (not RA4/RA6), but CTRL/SFSR/SFAR exist on every Armv8-M Main core.
 * ------------------------------------------------------------------------ */
typedef struct
{
    volatile uint32_t CTRL, TYPE, RNR, RBAR, RLAR, SFSR, SFAR;
} tz_sau_t;
#define TZ_SAU               ((tz_sau_t *) 0xE000EDD0UL)
#define SAU_CTRL_ENABLE      0x1UL
#define SAU_CTRL_ALLNS       0x2UL
#define SAU_ADDR_MASK        0xFFFFFFE0UL
#define SAU_RLAR_NSC         0x2UL
#define SAU_RLAR_ENABLE      0x1UL

typedef void (*ns_reset_t)(void) __attribute__((cmse_nonsecure_call));

static volatile uint32_t ns_started;
static volatile uint32_t ns_watch_ms;
static volatile uint32_t faults_to_ns;

#if TZ_FAMILY_RA8
static void sau_region(uint32_t n, uint32_t base, uint32_t limit, uint32_t nsc)
{
    TZ_SAU->RNR = n;
    TZ_SAU->RBAR = base & SAU_ADDR_MASK;
    TZ_SAU->RLAR = (limit & SAU_ADDR_MASK) | (nsc ? SAU_RLAR_NSC : 0U) | SAU_RLAR_ENABLE;
}
#endif

void tz_secure_init(void)
{
    tz_demo_status.core_tz_init =
        ((TZ_SAU->CTRL & (SAU_CTRL_ENABLE | SAU_CTRL_ALLNS)) != 0U) ? 1U : 0U;

#if TZ_FAMILY_RA8
    /* RA8: the SAU decides together with the IDAU. Same regions as the
     * RA8M1 core: NSC at the top of Secure flash + the NS alias windows. */
    if (!tz_demo_status.core_tz_init)
    {
        const uint32_t nsc_end = TZ_CODE_S_BASE + TZ_CODE_S_TOTAL;

        TZ_SAU->CTRL = 0U;
        sau_region(0U, nsc_end - TZ_CODE_NSC_BYTES, nsc_end - 1UL, 1U); /* gateway veneers  */
        sau_region(1U, 0x10000000UL, 0x1FFFFFFFUL, 0U);               /* NS code aliases  */
        sau_region(2U, 0x30000000UL, 0x3FFFFFFFUL, 0U);               /* NS SRAM/DF       */
        sau_region(3U, 0x50000000UL, 0xDFFFFFFFUL, 0U);               /* NS peripherals   */
        TZ_SAU->CTRL = SAU_CTRL_ENABLE;
        __DSB();
        __ISB();
#if defined(__ICACHE_PRESENT) && (__ICACHE_PRESENT == 1U)
        SCB_InvalidateICache();
#endif
    }

    /* RA8: SRAM (and Standby SRAM) boundaries are registers, written at every
     * boot. They are protected by PRCR.PRC4. */
    R_SYSTEM->PRCR = (uint16_t) (0xA500U | 0x10U);
    TZ_REG(TZ_REG_SRAM0_ADDR) = TZ_EXP_SRAM0;
    TZ_REG(TZ_REG_SRAM1_ADDR) = TZ_EXP_SRAM1;
#if TZ_HAS_STANDBY_SRAM
    TZ_REG(TZ_REG_STBY_ADDR) = TZ_EXP_STBY;
#endif
    __DSB();
    R_SYSTEM->PRCR = (uint16_t) 0xA500U;
#else
#if TZ_BOUNDARY_SET_AT_BOOT
    /* RA4E2/RA4T1/RA6E2/RA6T3 have no DLM: the boundary is not an option
     * setting but these registers, written at every boot (FSP does the same
     * in R_BSP_SecurityInit). They are protected by PRCR.PRC4. */
    R_SYSTEM->PRCR = (uint16_t) (0xA500U | 0x10U);
    TZ_REG(TZ_REG_CFS_ADDR) = TZ_EXP_CFS;                   /* Secure+NSC end  */
    TZ_REG(TZ_REG_CFNSC_ADDR) = tz_exp_cf_nsc_start();      /* NSC start       */
    TZ_REG(TZ_REG_DFS_ADDR) = TZ_EXP_DFS;
    TZ_REG(TZ_REG_SRAM0_ADDR) = TZ_EXP_SRAM0;               /* SRAM Secure end */
    TZ_REG(TZ_REG_SRAMNSC_ADDR) = tz_exp_sram_nsc_start();  /* SRAM NSC start  */
    __DSB();
    R_SYSTEM->PRCR = (uint16_t) 0xA500U;
#endif

    /* RA4/RA6: no SAU regions. ALLNS=1 lets the IDAU (the boundaries above,
     * or the option settings programmed by rfp-cli) alone decide. */
    if (!tz_demo_status.core_tz_init)
    {
        TZ_SAU->CTRL = SAU_CTRL_ALLNS;
        __DSB();
        __ISB();
    }
#endif

    /* Let the Non-secure program use the FPU (CP10/CP11). */
    SCB->NSACR |= (3UL << 10U);
    __DSB();
    __ISB();
}

void tz_sram_nsc_window(void)
{
#if TZ_FAMILY_RA8
    /* Optional SRAM NSC window via SAU region 4 (RA4/RA6: IDAU option). */
    uint32_t saved = TZ_SAU->RNR;
    uint32_t s_total = TZ_SRAM_S_TOTAL_OFFSET;              /* Secure + NSC end */
    volatile uint32_t nsc = TZ_GUI_SRAM_NSC_BYTES;   /* 0 = no SRAM NSC window */

    TZ_SAU->RNR = 4U;
    if ((nsc != 0U) && (s_total >= nsc))
    {
        uint32_t end = TZ_SRAM_S_BASE + s_total;
        TZ_SAU->RBAR = (end - nsc) & SAU_ADDR_MASK;
        TZ_SAU->RLAR = ((end - 1U) & SAU_ADDR_MASK) | SAU_RLAR_NSC | SAU_RLAR_ENABLE;
    }
    else
    {
        TZ_SAU->RBAR = 0U;
        TZ_SAU->RLAR = 0U;
    }
    TZ_SAU->RNR = saved;
    __DSB();
    __ISB();
#endif
}

uint32_t tz_code_nsc_ok(void)
{
#if TZ_FAMILY_RA8
    /* SAU region 0 must cover exactly the NSC window ... */
    uint32_t saved = TZ_SAU->RNR;
    uint32_t start = TZ_CODE_S_BASE + tz_exp_cf_nsc_start();
    uint32_t limit = TZ_CODE_S_BASE + TZ_CODE_S_TOTAL - 1U;
    uint32_t ok;

    TZ_SAU->RNR = 0U;
    ok = (((TZ_SAU->RBAR & SAU_ADDR_MASK) == (start & SAU_ADDR_MASK)) &&
          ((TZ_SAU->RLAR & SAU_ADDR_MASK) == (limit & SAU_ADDR_MASK)) &&
          (0U != (TZ_SAU->RLAR & SAU_RLAR_NSC)) &&
          (0U != (TZ_SAU->RLAR & SAU_RLAR_ENABLE))) ? 1U : 0U;
    TZ_SAU->RNR = saved;
#else
    /* ... RA4/RA6: CFSAMONB must hold the NSC start. */
    uint32_t ok = ((TZ_REG(TZ_REG_CFNSC_ADDR) & TZ_REG_CFNSC_MASK) == tz_exp_cf_nsc_start()) ? 1U : 0U;
#endif
    /* ... and test_ns must really have come through a gateway. */
    return ok && ns_started;
}

/* ---------------------------------------------------------------------------
 * Fault routing: BusFault/HardFault/NMI go to the Non-secure vector table,
 * so test_ns can recover from its own deliberate attacks.
 * ------------------------------------------------------------------------ */
void tz_route_faults_to_nonsecure(void)
{
    uint32_t keep = SCB->AIRCR & (SCB_AIRCR_PRIGROUP_Msk | SCB_AIRCR_SYSRESETREQS_Msk);
    SCB->AIRCR = (0x5FAUL << SCB_AIRCR_VECTKEY_Pos) | keep | SCB_AIRCR_BFHFNMINS_Msk;
    __DSB();
    __ISB();
    faults_to_ns = (0U != (SCB->AIRCR & SCB_AIRCR_BFHFNMINS_Msk)) ? 1U : 0U;
}

uint32_t tz_faults_routed_to_ns(void)
{
    return faults_to_ns;
}

/* ---------------------------------------------------------------------------
 * Start-up watchdog: if test_ns does not call its first gateway within 3 s,
 * its start-up code hung (typically a core SystemInit touching Secure clocks).
 * ------------------------------------------------------------------------ */
static void ns_startup_hung(void)
{
    help_page_t *p;
    help_reset();
    p = help_page("NS STARTUP HUNG", UI_BAD);
    help_add(p, UI_TEXT, "test_ns DID NOT CALL");
    help_add(p, UI_TEXT, "BACK WITHIN 3 SECONDS.");
    help_add_hex(p, UI_TEXT, "NS VECTOR ", NS_VECTOR_ALIAS);
    help_add(p, UI_WARN, "LIKELY CAUSE:");
    help_add(p, UI_TEXT, "THE CORE STARTUP IN THE");
    help_add(p, UI_TEXT, "NS IMAGE TOUCHES SECURE");
    help_add(p, UI_TEXT, "CLOCK REGISTERS AND");
    help_add(p, UI_TEXT, "WAITS FOREVER.");
    help_add(p, UI_WARN, "FIX: CORE MUST SKIP");
    help_add(p, UI_WARN, "CLOCK INIT IN NS IMAGE");
    help_add(p, UI_DIM, "(SEE RA8M1 init_clock.c)");
    help_show_forever(TZ_ERR_NS_HUNG);
}

void SysTick_Handler(void)
{
    if (ns_started || (++ns_watch_ms >= 3000U))
    {
        SysTick->CTRL = 0U;
        if (!ns_started) ns_startup_hung();
    }
}

static void ns_watchdog_start(void)
{
#if defined(FOSC_KHZ_VALUE)
    uint32_t reload = (uint32_t) FOSC_KHZ_VALUE;   /* CPU clock in kHz = ticks per ms */
    if ((reload > 1U) && (reload <= 0x01000000UL))
    {
        ns_watch_ms = 0U;
        SysTick->LOAD = reload - 1U;
        SysTick->VAL = 0U;
        NVIC_SetPriority(SysTick_IRQn, 0U);
        SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
    }
#endif
}

void tz_ns_mark_started(void)
{
    ns_started = 1U;
    SysTick->CTRL = 0U;
}

/* ---------------------------------------------------------------------------
 * The jump: read test_ns's vector table, give it its own stack and vector
 * table, and call its reset handler as a Non-secure function (BLXNS).
 * ------------------------------------------------------------------------ */
void tz_enter_nonsecure(void)
{
    const uint32_t *vt = (const uint32_t *) (uintptr_t) NS_VECTOR_ALIAS;
    cmse_address_info_t tt = cmse_TT((void *) (uintptr_t) NS_VECTOR_ALIAS);

    if (0U != tt.flags.secure)
    {
        tz_fatal("NS VECTOR SECURE", tt.value, NS_VECTOR_ALIAS);
    }

    const uint32_t ns_msp = vt[0];
    const uint32_t ns_pc = vt[1];
    if ((0U == (ns_pc & 1U)) || (ns_msp < 0x20000000UL) || (ns_msp >= 0x40000000UL))
    {
        tz_fatal("BAD NS VECTOR", ns_pc, ns_msp);
    }

    ns_reset_t ns_reset = (ns_reset_t) (uintptr_t) ns_pc;
    SCB_NS->VTOR = (uint32_t) (uintptr_t) vt;
    __TZ_set_MSP_NS(ns_msp);
    __DSB();
    __ISB();
    ns_watchdog_start();
    __enable_irq();
    ns_reset();                                   /* -> Non-secure world */

    tz_fatal("NS RETURNED", 0U, 0U);              /* test_ns must never return */
}
