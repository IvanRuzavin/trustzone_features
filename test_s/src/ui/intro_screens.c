/* ===========================================================================
 * intro_screens.c - the screens shown before any test runs
 * ======================================================================== */
#include "intro_screens.h"
#include "board_io.h"
#include "display.h"
#include "text_fmt.h"
#include "../tz_family.h"
#include "../tz_regions.h"
#include "../tz_status.h"

#ifndef TZ_DEMO_MCU_NAME
#define TZ_DEMO_MCU_NAME   "RENESAS RA"
#endif
#ifndef TZ_DEMO_BOARD_NAME
#define TZ_DEMO_BOARD_NAME ""
#endif

void intro_what_is_trustzone(void)
{
    ui_clear(UI_BG);
    ui_text(6U, "WHAT IS TRUSTZONE?", UI_TITLE);
    ui_text(30U, "ONE CPU, TWO WORLDS:", UI_TEXT);
    ui_text(52U, "SECURE (S)", UI_SECURE);
    ui_text(70U, " KEYS, BOOT, DRIVERS", UI_TEXT);
    ui_text(92U, "NON-SECURE (NS)", UI_NONSECURE);
    ui_text(110U, " THE USER APPLICATION", UI_TEXT);
    ui_text(132U, "NSC = GATEWAY", UI_NSC);
    ui_text(150U, " NS CALLS S ONLY HERE", UI_TEXT);
    ui_text(172U, "HARDWARE BLOCKS EVERY", UI_TEXT);
    ui_text(190U, "OTHER NS -> S ACCESS", UI_TEXT);
    screen_footer(216U);
    screen_wait_long();
}

void intro_how_demo_works(void)
{
    static const char *const steps[] =
    {
        "1 test_s (SECURE) BOOTS",
        "  AND SETS UP TRUSTZONE",
        "2 IT STARTS test_ns",
        "  (THE NON-SECURE APP)",
        "3 test_ns CALLS test_s",
        "  VIA NSC GATEWAYS",
        "4 EVERY MEMORY MAP IS",
        "  CHECKED ON THE CHIP",
        "5 test_ns ATTACKS THE",
        "  SECURE DATA: MUST FAIL",
    };

    ui_clear(UI_BG);
    ui_text(6U, "HOW THIS DEMO WORKS", UI_TITLE);
    for (uint32_t i = 0U; i < (sizeof(steps) / sizeof(steps[0])); ++i)
    {
        ui_text((uint16_t) (30U + (i * 18U)), steps[i], (steps[i][0] != ' ') ? UI_TEXT : UI_DIM);
    }
    screen_footer(216U);
    screen_wait_long();
}

void intro_boot_status(void)
{
    char b[TEXT_COLS + 1U] = {0};

    ui_clear(UI_BG);
    ui_text(8U, "TRUSTZONE DEMO", UI_TITLE);
    ui_text(32U, TZ_DEMO_MCU_NAME, UI_TEXT);
    ui_text(52U, TZ_DEMO_BOARD_NAME, UI_DIM);
    ui_text(72U, TZ_FAMILY_NAME, UI_TEXT);
    ui_text(100U, "SECURE BOOT: OK", UI_OK);
    ui_text(124U, tz_demo_status.core_tz_init ? "CORE TZ INIT: YES" : "CORE TZ INIT: BY DEMO",
            tz_demo_status.core_tz_init ? UI_OK : UI_WARN);
#if TZ_BOUNDARY_SET_AT_BOOT
    ui_text(148U, "BOUNDARY: SET AT BOOT", UI_OK);  /* no DLM: test_s wrote it */
#else
    ui_text(148U, "CHIP BOUNDARY: MATCH", UI_OK);   /* tz_preflight() passed */
#endif
    text_u32(b, tz_region_count);
    text_cat(b, " REGIONS TO CHECK");
    ui_text(172U, b, UI_TEXT);
    screen_footer(204U);
    screen_wait();
}

void intro_partition_overview(void)
{
    const uint16_t step = (tz_region_count <= 3U) ? 52U : 38U;

    ui_clear(UI_BG);
    ui_text(4U, "THIS CHIP'S PARTITION", UI_TITLE);
    for (uint32_t i = 0U; i < tz_region_count; ++i)
    {
        const tz_region_t *r = &tz_regions[i];
        const uint16_t y = (uint16_t) (26U + (i * step));
        char b[TEXT_COLS + 1U] = {0};

        text_cat(b, r->short_name);           /* "CODE  S 544KB NS 480KB" */
        text_pad(b, 6U);
        text_cat(b, "S ");
        text_size(b, r->s_only + r->nsc);
        text_cat(b, " NS ");
        text_size(b, r->ns);
        ui_text(y, b, UI_TEXT);
        ui_partition_bar(tz_region_parts(r), (uint16_t) (y + 18U), 12U, 0U, 0U);
    }
    if (tz_region_count <= 3U)
    {
        ui_text(188U, "GRN=S YEL=NSC RED=NS", UI_DIM);
    }
    screen_footer(216U);
    screen_wait_long();
}
