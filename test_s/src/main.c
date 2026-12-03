/* ===========================================================================
 * Renesas RA TrustZone demo - SECURE program (test_s)
 *
 * This program boots first, owns the display and LEDs, sets TrustZone up,
 * checks that the chip is partitioned like the build, and then starts the
 * Non-secure program (test_ns). From then on it only runs when test_ns
 * calls one of its gateways (tz_gateways.c).
 *
 * Where to look:
 *   tz_family.h        RA4/RA6 vs RA8 differences, expected boundary values
 *   tz_regions.c       the chip's memory map: Secure / NSC / Non-secure
 *   tz_secure_init.c   SAU, SRAM boundaries, jump to Non-secure
 *   tz_preflight.c     setup checks with on-screen fixes
 *   tz_gateways.c      the functions test_ns may call
 *   tz_map_tests.c     memory-map screens + hardware checks
 *   tz_access_tests.c  the attacks and their verdicts
 *   tz_faults.c        Secure fault handlers
 *   ui/                display, LEDs/button, explainer screens
 * ======================================================================== */
#include "mcu.h"
#include "tz_family.h"
#include "tz_preflight.h"
#include "tz_regions.h"
#include "tz_secure_init.h"
#include "tz_status.h"
#include "ui/board_io.h"
#include "ui/display.h"
#include "ui/intro_screens.h"

#ifndef TZ_DEMO_EXPLAIN
#define TZ_DEMO_EXPLAIN 1
#endif

int main(void)
{
    /* Report Secure, bus and memory faults through their own handlers. */
    SCB->SHCSR |= SCB_SHCSR_SECUREFAULTENA_Msk | SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_MEMFAULTENA_Msk;

    tz_demo_status.family_ra8 = TZ_FAMILY_RA8;
    tz_demo_status.stage = TZ_STAGE_BOOT;

    /* 1. Board: LEDs, button, display. */
    board_io_init();
    tz_demo_status.has_display = display_init();

    /* 2. TrustZone: build the region table, configure SAU/boundaries. */
    tz_regions_init();
    tz_secure_init();

    /* 3. Is the setup right? If not, explain the fix and stop here. */
    tz_preflight();
    tz_sram_nsc_window();

    /* 4. Tell the viewer what is about to happen. */
#if TZ_DEMO_EXPLAIN
    intro_what_is_trustzone();
    intro_how_demo_works();
#endif
    intro_boot_status();
#if TZ_DEMO_EXPLAIN
    intro_partition_overview();
#endif

    /* 5. Hand over to the Non-secure world. Never returns: from now on
     *    test_ns drives the demo through the gateways. */
    tz_route_faults_to_nonsecure();
    tz_enter_nonsecure();
}
