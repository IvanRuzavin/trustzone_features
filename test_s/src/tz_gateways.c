/* ===========================================================================
 * tz_gateways.c - the ONLY Secure functions the Non-secure world may call
 *
 * __attribute__((cmse_nonsecure_entry)) makes the compiler:
 *   - generate a gateway veneer (SG instruction) placed in the NSC window,
 *   - clear registers on return so no Secure data leaks back,
 *   - return with BXNS to the Non-secure caller.
 * The linker writes the veneer addresses into secure.o (the "import
 * library") which test_ns links against. See common/tz_gateway_api.h.
 *
 * Each gateway is a thin wrapper; the real work is in the tz_* modules.
 * ======================================================================== */
#include <arm_cmse.h>
#include "tz_gateway_api.h"
#include "tz_access_tests.h"
#include "tz_faults.h"
#include "tz_map_tests.h"
#include "tz_regions.h"
#include "tz_secure_init.h"
#include "tz_status.h"
#include "ui/board_io.h"
#include "ui/display.h"
#include "ui/text_fmt.h"

#define TZ_GATEWAY __attribute__((cmse_nonsecure_entry))

/* 1. First call from test_ns: the Non-secure world is alive. */
TZ_GATEWAY void tz_ns_started(void)
{
    char b[TEXT_COLS + 1U] = {0};

    tz_ns_mark_started();
    tz_demo_status.stage = TZ_STAGE_NS_RUNNING;

    ui_clear(UI_BG);
    ui_text(16U, "TRUSTZONE DEMO", UI_TITLE);
    ui_text(48U, "NON-SECURE ACTIVE", UI_TEXT);
    ui_text(80U, "NSC CALL ALLOWED", UI_OK);
    ui_text(112U, "RESULT: EXPECTED", UI_OK);
    text_cat(b, "NEXT: ");
    text_u32(b, tz_region_count);
    text_cat(b, " MEMORY MAPS");
    ui_text(154U, b, UI_TEXT);
    screen_footer(184U);
    screen_wait();
}

/* 2. Memory-map walkthrough. */
TZ_GATEWAY void tz_run_memory_tests(void)
{
    tz_map_tests_run();
}

/* 3. Attacks. */
TZ_GATEWAY void tz_access_tests_begin(void)
{
    tz_access_begin();
}

TZ_GATEWAY uint32_t tz_access_region_count(void)
{
    return tz_region_count;
}

TZ_GATEWAY uint32_t tz_access_prepare(uint32_t region)
{
    /* Never trust a Non-secure argument: check the range. */
    return (region < tz_region_count) ? tz_access_prepare_region(region) : TZ_ACCESS_MODE_NA;
}

TZ_GATEWAY uint32_t tz_access_probe_address(void)
{
    return tz_access_target();
}

TZ_GATEWAY uint32_t tz_access_register_recovery(uint32_t read_fault_site, uint32_t read_resume,
                                                uint32_t write_fault_site, uint32_t write_resume)
{
    return tz_access_arm_recovery(read_fault_site, read_resume, write_fault_site, write_resume);
}

TZ_GATEWAY void tz_access_report(uint32_t region, uint32_t read_before,
                                 uint32_t read_after, uint32_t fault_mask)
{
    tz_access_judge(region, read_before, read_after, fault_mask);
}

TZ_GATEWAY void tz_access_tests_end(void)
{
    tz_access_end();
}

/* Something went wrong in test_ns. */
TZ_GATEWAY void tz_ns_fault(uint32_t status, uint32_t address)
{
    tz_fatal("NS FAULT", status, address);
}
