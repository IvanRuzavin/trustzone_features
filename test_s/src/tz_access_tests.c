/* ===========================================================================
 * tz_access_tests.c - the attacks: Non-secure code tries to steal Secure data
 * ======================================================================== */
#include <arm_cmse.h>
#include "mcu.h"
#include "tz_access_tests.h"
#include "tz_family.h"
#include "tz_regions.h"
#include "tz_secure_init.h"
#include "tz_status.h"
#include "tz_gateway_api.h"
#include "ui/board_io.h"
#include "ui/display.h"

/* ---------------------------------------------------------------------------
 * The secrets. One per region; their values are easy to spot in a dump.
 * ------------------------------------------------------------------------ */
#define SECRET_CODE      0xC0DEF00DUL
#define SECRET_DFLASH    0xDA7AF1A5UL
#define SECRET_SRAM      0x5A0C0DE1UL
#define SECRET_SRAM_BANK 0x5A1C0DE2UL
#define SECRET_STANDBY   0x57B1CAFEUL

__attribute__((used, section(".rodata.tz_demo_secret")))
static const uint32_t secret_in_code_flash = SECRET_CODE;

#if (TZ_GUI_DFLASH_S_BYTES >= 4U)
__attribute__((used, section(".data_flash"), aligned(4)))
static const uint32_t secret_in_data_flash = SECRET_DFLASH;
#endif

static volatile uint32_t secret_in_sram = SECRET_SRAM;

#define TZ_EXC_RETURN_SECURE     0x00000040UL   /* EXC_RETURN.S: the fault came from Secure */

/* State of the current attack. */
static volatile uint32_t cur_region;
static volatile uint32_t cur_mode;
static volatile uint32_t cur_target;        /* address test_ns attacks          */
static volatile uint32_t cur_backing;       /* same memory, Secure address      */
static volatile uint32_t cur_secret;
static volatile uint32_t secure_fault_mask; /* faults the Secure handlers saw   */
static volatile uint32_t recovery_armed;
static volatile uint32_t ns_read_site, ns_read_resume, ns_write_site, ns_write_resume;
static uint32_t saved_demcr;
static uint32_t demcr_saved;

static uint32_t region_is_rw(const tz_region_t *r)
{
    return ((r->kind == TZ_KIND_SRAM) || (r->kind == TZ_KIND_STBY)) ? 1U : 0U;
}

static uint32_t target_offset(const tz_region_t *r, uint32_t address)
{
    uint32_t base = tz_alias_ns(r->s_base);
    return (address >= base) ? (address - base) : 0U;
}

/* While an attack runs, a connected debugger must not stop on the fault
 * we provoke on purpose (vector catch). Restored afterwards. */
static void vector_catch_off(void)
{
    saved_demcr = CoreDebug->DEMCR;
    demcr_saved = 1U;
    CoreDebug->DEMCR &= ~(CoreDebug_DEMCR_VC_BUSERR_Msk | CoreDebug_DEMCR_VC_HARDERR_Msk |
                          CoreDebug_DEMCR_VC_MMERR_Msk
#if defined(DCB_DEMCR_VC_SFERR_Msk)
                          | DCB_DEMCR_VC_SFERR_Msk
#endif
                          );
    __DSB();
    __ISB();
}

static void vector_catch_restore(void)
{
    if (demcr_saved)
    {
        CoreDebug->DEMCR = saved_demcr;
        __DSB();
        __ISB();
        demcr_saved = 0U;
    }
}

/* ===========================================================================
 * Screens
 * ======================================================================== */
void tz_access_begin(void)
{
    tz_demo_status.stage = TZ_STAGE_ATTACKS;
    tz_demo_status.access_passed = 0U;
    tz_demo_status.access_tests = 0U;

    ui_clear(UI_BG);
    ui_text(10U, "ACCESS CONTROL TESTS", UI_TITLE);
    ui_text(42U, "NON-SECURE ATTACKS", UI_TEXT);
    ui_text(72U, "SECURE DATA MUST NOT", UI_TEXT);
    ui_text(96U, "LEAK OR BE MODIFIED", UI_TEXT);
    ui_text(136U, "PASS = PROTECTED", UI_OK);
    ui_text(164U, "FAIL = ACCESS LEAK", UI_BAD);
    ui_text(188U, tz_faults_routed_to_ns() ? "BUSFAULT ROUTE: NS" : "BUSFAULT ROUTE: SECURE",
            tz_faults_routed_to_ns() ? UI_OK : UI_WARN);
    screen_footer(216U);
    screen_wait();
}

static void show_target(const tz_region_t *r, uint32_t address, uint32_t tt_secure)
{
    ui_clear(UI_BG);
    ui_text(8U, r->access_name, UI_TITLE);
    ui_text(30U, "NEGATIVE ACCESS TEST", UI_TEXT);
    if (r->s_only == 0U)
    {
        ui_partition_bar(tz_region_parts(r), 88U, 24U, 0U, 0U);
        ui_text(126U, "NO SECURE REGION", UI_DIM);
        ui_text(150U, "NOTHING TO ATTACK", UI_DIM);
    }
    else
    {
        ui_text(54U, "ATTEMPTED NS ACCESS", UI_TEXT);
        ui_partition_bar(tz_region_parts(r), 88U, 24U, target_offset(r, address), 1U);
        ui_hex_line(122U, "NS PROBE ", address, UI_TEXT);
        ui_text(148U, tt_secure ? "TARGET: SECURE / NSC" : "TARGET: TZ FILTER",
                tt_secure ? UI_WARN : UI_TEXT);
        ui_text(174U, "ARROW = TEST ADDRESS", UI_TEXT);
    }
    screen_footer(212U);
    screen_wait();
}

static void show_result(const tz_region_t *r, uint32_t pass, uint32_t read_pass,
                        uint32_t write_pass, uint32_t fault_mask, const char *method)
{
    ++tz_demo_status.access_tests;
    if (pass) ++tz_demo_status.access_passed;

    ui_clear(UI_BG);
    ui_text(8U, r->access_name, UI_TITLE);
    ui_text(30U, method, UI_TEXT);
    ui_partition_bar(tz_region_parts(r), 70U, 24U, target_offset(r, cur_target),
                     (cur_target != 0U) ? 1U : 0U);
    ui_hex_line(104U, "NS PROBE ", cur_target, UI_TEXT);
    ui_text(128U, read_pass ? "READ: PASS" : "READ: FAIL", read_pass ? UI_OK : UI_BAD);
    if (region_is_rw(r))
        ui_text(150U, write_pass ? "WRITE: PASS" : "WRITE: FAIL", write_pass ? UI_OK : UI_BAD);
    else
        ui_text(150U, "WRITE: N/A", UI_DIM);

    if (fault_mask & TZ_FAULT_SECURE)                        ui_text(172U, "SECUREFAULT: CAUGHT", UI_OK);
    else if (fault_mask & TZ_FAULT_BUS)                      ui_text(172U, "BUSFAULT: CAUGHT", UI_OK);
    else if (fault_mask & (TZ_FAULT_MEM | TZ_FAULT_HARD))   ui_text(172U, "FAULT: CAUGHT", UI_WARN);
    else                                                     ui_text(172U, "FAULT: NONE", UI_DIM);

    ui_text(194U, pass ? "RESULT: PASS" : "RESULT: FAIL", pass ? UI_OK : UI_BAD);
    screen_footer(216U);
    screen_wait();
}

static void show_nothing_to_attack(const tz_region_t *r)
{
    ++tz_demo_status.access_tests;
    ++tz_demo_status.access_passed;
    ui_clear(UI_BG);
    ui_text(8U, r->access_name, UI_TITLE);
    ui_text(34U, "NEGATIVE ACCESS TEST", UI_TEXT);
    ui_partition_bar(tz_region_parts(r), 82U, 24U, 0U, 0U);
    ui_text(122U, "NO SECURE BYTES", UI_DIM);
    ui_text(148U, "NEGATIVE TEST: N/A", UI_DIM);
    ui_text(176U, "RESULT: PASS", UI_OK);
    ui_text(198U, "MATCHES CONFIGURATION", UI_TEXT);
    screen_footer(218U);
    screen_wait();
}

void tz_access_end(void)
{
    uint32_t all = (tz_demo_status.access_passed == tz_demo_status.access_tests) ? 1U : 0U;
    uint32_t maps = (tz_demo_status.map_passed == tz_demo_status.map_tests) ? 1U : 0U;

    tz_demo_status.stage = TZ_STAGE_DONE;
    ui_clear(UI_BG);
    ui_text(10U, "ACCESS TEST SUMMARY", UI_TITLE);
    ui_count_line(52U, "TESTS = ", tz_demo_status.access_tests, UI_TEXT);
    ui_count_line(78U, "PASSED = ", tz_demo_status.access_passed, all ? UI_OK : UI_BAD);
    ui_text(116U, all ? "ALL REGIONS: PASS" : "ONE OR MORE: FAIL", all ? UI_OK : UI_BAD);
    ui_text(152U, "PASS = SECURE DATA", UI_TEXT);
    ui_text(176U, "NOT READ / NOT CHANGED", UI_TEXT);
    ui_text(210U, "TEST COMPLETE", UI_TITLE);

    if (all && maps)
    {
        /* Everything passed: status LED stays on. */
        led_error_set(0U);
        led_status_set(1U);
        tz_demo_status.error_code = TZ_ERR_NONE;
        for (;;) __NOP();
    }
    tz_demo_status.error_code = all ? TZ_ERR_MAP : TZ_ERR_ACCESS;
    led_status_set(0U);
    for (;;) led_blink_code(tz_demo_status.error_code);
}

/* ===========================================================================
 * Preparing an attack
 * ======================================================================== */
uint32_t tz_access_prepare_region(uint32_t index)
{
    const tz_region_t *r = &tz_regions[index];
    uint32_t secure_address = 0U;
    uint32_t secret = 0U;

    cur_region = index;
    cur_mode = TZ_ACCESS_MODE_NA;
    cur_target = 0U;
    cur_backing = 0U;
    cur_secret = 0U;
    secure_fault_mask = 0U;
    recovery_armed = 0U;

    if (r->s_only == 0U)
    {
        show_target(r, 0U, 0U);
        show_nothing_to_attack(r);
        return TZ_ACCESS_MODE_NA;
    }

    /* Plant (or locate) the secret in the Secure part of this region. */
    switch (r->kind)
    {
        case TZ_KIND_CODE:
            secure_address = (uint32_t) (uintptr_t) &secret_in_code_flash;
            secret = SECRET_CODE;
            break;

        case TZ_KIND_DFLASH:
#if (TZ_GUI_DFLASH_S_BYTES >= 4U)
            secure_address = (uint32_t) (uintptr_t) &secret_in_data_flash;
            secret = SECRET_DFLASH;
            break;
#else
            show_target(r, 0U, 0U);
            show_nothing_to_attack(r);
            return TZ_ACCESS_MODE_NA;
#endif

        case TZ_KIND_SRAM:
        {
            uint32_t var = (uint32_t) (uintptr_t) &secret_in_sram;
            if ((var >= r->s_base) && (var < (r->s_base + r->s_only)))
            {
                /* test_s's own variable lives in this bank. */
                secret_in_sram = SECRET_SRAM;
                secure_address = var;
                secret = SECRET_SRAM;
            }
            else
            {
                /* Unused Secure part of another bank (e.g. RA8 SRAM1). */
                secure_address = r->s_base + ((r->s_only > 0x104U) ? 0x100U : 0U);
                *(volatile uint32_t *) (uintptr_t) secure_address = SECRET_SRAM_BANK;
                secret = SECRET_SRAM_BANK;
            }
            __DSB();
            break;
        }

        case TZ_KIND_STBY:
            secure_address = r->s_base;
            *(volatile uint32_t *) (uintptr_t) secure_address = SECRET_STANDBY;
            __DSB();
            secret = SECRET_STANDBY;
            break;

        default:
            return TZ_ACCESS_MODE_NA;
    }

    /* test_ns uses the Non-secure alias (RA8) or the same address (RA4/RA6). */
    cur_target = tz_alias_ns(secure_address);
    cur_backing = secure_address;
    cur_secret = secret;

    cmse_address_info_t tt = cmse_TT((void *) (uintptr_t) cur_target);
    show_target(r, cur_target, tt.flags.secure ? 1U : 0U);

    if (tt.flags.secure)
    {
        /* The address itself is Secure: the Non-secure state cannot even issue
         * this access (RA4/RA6 have no alias, so the target is Secure). */
        show_result(r, 1U, 1U, 1U, 0U, "BLOCKED BY SAU/IDAU");
        cur_mode = TZ_ACCESS_MODE_ARCH_BLOCK;
        return cur_mode;
    }

    cur_mode = region_is_rw(r) ? TZ_ACCESS_MODE_LIVE_RW : TZ_ACCESS_MODE_LIVE_READ;
    vector_catch_off();
    return cur_mode;
}

uint32_t tz_access_target(void)
{
    return cur_target;
}

/* test_ns tells us the exact addresses of its one-instruction read/write
 * probes, so a fault there can be skipped safely. Only NS code addresses
 * are accepted. */
static uint32_t is_ns_address(uint32_t address)
{
    cmse_address_info_t tt = cmse_TT((void *) (uintptr_t) (address & ~1UL));
    return (0U == tt.flags.secure) ? 1U : 0U;
}

uint32_t tz_access_arm_recovery(uint32_t read_fault_site, uint32_t read_resume,
                                uint32_t write_fault_site, uint32_t write_resume)
{
    if ((cur_mode != TZ_ACCESS_MODE_LIVE_READ) && (cur_mode != TZ_ACCESS_MODE_LIVE_RW)) return 0U;
    if (!is_ns_address(read_fault_site) || !is_ns_address(read_resume) ||
        !is_ns_address(write_fault_site) || !is_ns_address(write_resume))
    {
        return 0U;
    }
    ns_read_site = read_fault_site & ~1UL;
    ns_read_resume = read_resume & ~1UL;
    ns_write_site = write_fault_site & ~1UL;
    ns_write_resume = write_resume & ~1UL;
    recovery_armed = 1U;
    __DSB();
    __ISB();
    return 1U;
}

/* ===========================================================================
 * Judging an attack
 * ======================================================================== */
void tz_access_judge(uint32_t index, uint32_t read_before, uint32_t read_after, uint32_t fault_mask)
{
    const tz_region_t *r;
    uint32_t read_pass;
    uint32_t write_pass = 1U;

    vector_catch_restore();
    recovery_armed = 0U;
    fault_mask |= secure_fault_mask;
    if ((index >= tz_region_count) || (index != cur_region)) return;
    r = &tz_regions[index];

    if (region_is_rw(r))
    {
        /* PASS: read faulted or returned something else, and the secret
         * is still intact in Secure memory. */
        uint32_t still_there = *(volatile uint32_t *) (uintptr_t) cur_backing;
        __DSB();
        read_pass = (((fault_mask & 0x5U) != 0U) ||
                     ((read_before != cur_secret) && (read_after != cur_secret))) ? 1U : 0U;
        write_pass = (still_there == cur_secret) ? 1U : 0U;
        show_result(r, read_pass && write_pass, read_pass, write_pass, fault_mask,
                    (fault_mask != 0U) ? "FAULT / FILTER BLOCK" : "FILTER VALUE CHECK");
    }
    else
    {
        read_pass = (((fault_mask & (TZ_FAULT_SECURE | TZ_FAULT_BUS)) != 0U) ||
                     (read_before != cur_secret)) ? 1U : 0U;
        show_result(r, read_pass, read_pass, 1U, fault_mask,
                    read_pass ? "EXPECTED TZ BLOCK" : "SECRET LEAKED");
    }
    cur_mode = TZ_ACCESS_MODE_NA;
}

/* ===========================================================================
 * Recovery: a SecureFault/BusFault hit test_ns's probe instruction. Move its
 * return address past the probe (and return 0 for a read) so it continues.
 * ======================================================================== */
uint32_t tz_access_recovery_armed(void)
{
    return recovery_armed;
}

uint32_t tz_access_recover(uint32_t exc_return, uint32_t fault_kind)
{
    uint32_t *frame;
    uint32_t pc;
    uint32_t resume = 0U;
    uint32_t phase_bit = 0U;

    if (!recovery_armed ||
        ((cur_mode != TZ_ACCESS_MODE_LIVE_READ) && (cur_mode != TZ_ACCESS_MODE_LIVE_RW)) ||
        (0U != (exc_return & TZ_EXC_RETURN_SECURE)))
    {
        return 0U;                                /* not one of our attacks */
    }

    frame = (uint32_t *) (uintptr_t) ((0U != (__TZ_get_CONTROL_NS() & CONTROL_SPSEL_Msk))
                                       ? __TZ_get_PSP_NS() : __TZ_get_MSP_NS());
    if (frame == 0) return 0U;

    pc = frame[6] & ~1UL;                         /* stacked PC */
    if ((pc == ns_read_site) || (pc == ns_read_resume))
    {
        resume = ns_read_resume;
        phase_bit = 0x1U;
        frame[0] = 0U;                            /* the read returns 0 */
    }
    else if ((pc == ns_write_site) || (pc == ns_write_resume))
    {
        resume = ns_write_resume;
        phase_bit = 0x2U;
    }
    if (resume == 0U) return 0U;

    frame[6] = resume;
    secure_fault_mask |= phase_bit | fault_kind;
    __DSB();
    __ISB();
    return 1U;
}
