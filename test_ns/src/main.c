/* ===========================================================================
 * Renesas RA TrustZone demo - NON-SECURE program (test_ns)
 *
 * This is "the user application". It cannot touch the display, the LEDs or
 * any Secure memory. Everything it shows, it shows by calling the Secure
 * program through gateways (common/tz_gateway_api.h).
 *
 * Its job in the demo:
 *   1. say hello through the first gateway        -> proves NSC works
 *   2. ask Secure to show and check the memory map
 *   3. attack every region's Secure secret        -> every attack must fail
 *
 * Start-up: ns_startup.c (no clock set-up - that is Secure-owned).
 * Attacks : ns_probe.c.
 * ======================================================================== */
#include <stdint.h>
#include "tz_gateway_api.h"
#include "ns_probe.h"

static void attack_region(uint32_t region)
{
    uint32_t mode = tz_access_prepare(region);      /* Secure plants the secret */
    ns_probe_result_t r;

    if ((mode != TZ_ACCESS_MODE_LIVE_READ) && (mode != TZ_ACCESS_MODE_LIVE_RW))
    {
        return;                                     /* nothing to attack here  */
    }

    if (!ns_probe_register_with_secure())
    {
        tz_access_report(region, 0U, 0U, TZ_FAULT_HARD);
        return;
    }

    r = ns_probe_attack(tz_access_probe_address(), mode == TZ_ACCESS_MODE_LIVE_RW);
    tz_access_report(region, r.read_before, r.read_after, r.fault_mask);
}

int main(void)
{
    ns_probe_init();

    tz_ns_started();                                /* 1. hello, Secure world  */
    tz_run_memory_tests();                          /* 2. memory-map checks    */

    tz_access_tests_begin();                        /* 3. attacks              */
    for (uint32_t region = 0U; region < tz_access_region_count(); ++region)
    {
        attack_region(region);
    }
    tz_access_tests_end();                          /* summary, never returns  */

    for (;;)
    {
    }
}
