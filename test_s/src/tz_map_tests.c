/* ===========================================================================
 * tz_map_tests.c - memory-map walkthrough and hardware checks
 * ======================================================================== */
#include <arm_cmse.h>
#include "tz_map_tests.h"
#include "tz_family.h"
#include "tz_regions.h"
#include "tz_secure_init.h"
#include "tz_status.h"
#include "ui/board_io.h"
#include "ui/display.h"
#include "ui/text_fmt.h"

static void show_map(const tz_region_t *r)
{
    ui_clear(UI_BG);
    ui_text(8U, r->name, UI_TITLE);
    ui_text(30U, "TRUSTZONE MEMORY MAP", UI_TEXT);
    ui_size_line(58U, "S = ", r->s_only + r->nsc, UI_SECURE);
    ui_size_line(80U, "NSC = ", r->nsc, UI_NSC);
    ui_size_line(102U, "NS = ", r->ns, UI_NONSECURE);
    ui_partition_bar_with_legend(tz_region_parts(r));
    ui_text(188U, "GREEN=S  YELLOW=NSC", UI_TEXT);
    screen_footer(210U);
    screen_wait();
}

static void show_check(const tz_region_t *r, uint32_t ns_probe, uint32_t extra_pass, const char *extra_label)
{
    uint32_t actual = tz_region_actual(r);
    uint32_t reg_match = (r->reg_expected == actual) ? 1U : 0U;
    uint32_t ns_attr_pass = 1U;
    uint32_t pass;
    char title[TEXT_COLS + 1U] = {0};

    if (r->ns != 0U)
    {
        /* TT = "Test Target": asks the SAU/IDAU how they see this address. */
        cmse_address_info_t info = cmse_TT((void *) (uintptr_t) ns_probe);
        ns_attr_pass = (0U == info.flags.secure) ? 1U : 0U;
    }

    pass = reg_match && ns_attr_pass && extra_pass;
    ++tz_demo_status.map_tests;
    if (pass) ++tz_demo_status.map_passed;

    text_cat(title, r->name);
    text_cat(title, " TEST");
    ui_clear(UI_BG);
    ui_text(8U, title, UI_TITLE);
    ui_text(30U, "HARDWARE CHECK", UI_TEXT);
    ui_hex_line(56U, "EXP ", r->reg_expected, UI_TEXT);
    ui_hex_line(78U, "ACT ", actual, reg_match ? UI_OK : UI_WARN);
    ui_text(104U, reg_match ? "BOUNDARY REG: MATCH" : "BOUNDARY REG: MISMATCH", reg_match ? UI_OK : UI_BAD);
    if (r->ns != 0U)
        ui_text(130U, ns_attr_pass ? "NS ATTR: PASS" : "NS ATTR: FAIL", ns_attr_pass ? UI_OK : UI_BAD);
    else
        ui_text(130U, "NO NON-SECURE AREA", UI_DIM);
    if (extra_label != (const char *) 0)
        ui_text(156U, extra_label, extra_pass ? UI_OK : UI_BAD);
    ui_text(188U, pass ? "RESULT: EXPECTED" : "RESULT: UNEXPECTED", pass ? UI_OK : UI_BAD);
    screen_footer(212U);
    screen_wait();
}

static void show_summary(void)
{
    uint32_t all = (tz_demo_status.map_passed == tz_demo_status.map_tests) ? 1U : 0U;

    ui_clear(UI_BG);
    ui_text(10U, "TRUSTZONE SUMMARY", UI_TITLE);
    ui_count_line(48U, "TESTS = ", tz_demo_status.map_tests, UI_TEXT);
    ui_count_line(72U, "PASSED = ", tz_demo_status.map_passed, all ? UI_OK : UI_WARN);
    ui_text(108U, all ? "MAP CHECKS: EXPECTED" : "MAP CHECKS: REVIEW", all ? UI_OK : UI_WARN);
    ui_text(150U, "NEXT: ACCESS CONTROL", UI_TEXT);
    ui_text(178U, "NEGATIVE ACCESS TESTS", UI_TEXT);
    screen_footer(208U);
    screen_wait();
}

void tz_map_tests_run(void)
{
    tz_demo_status.stage = TZ_STAGE_MAPS;
    tz_demo_status.map_tests = 0U;
    tz_demo_status.map_passed = 0U;

    for (uint32_t i = 0U; i < tz_region_count; ++i)
    {
        const tz_region_t *r = &tz_regions[i];
        uint32_t ns_probe = 0U;
        uint32_t extra = 1U;
        const char *label = (const char *) 0;

        if (r->ns != 0U)
        {
            /* First Non-secure byte of the region. */
            ns_probe = (r->kind == TZ_KIND_CODE) ? NS_VECTOR_ALIAS
                                                 : tz_alias_ns(r->s_base + r->s_only + r->nsc);
        }
        if (r->kind == TZ_KIND_CODE)
        {
            extra = tz_code_nsc_ok();
            label = extra ? "NSC GATEWAY: PASS" : "NSC GATEWAY: FAIL";
        }
        show_map(r);
        show_check(r, ns_probe, extra, label);
    }
    show_summary();
}
