/* ===========================================================================
 * tz_secure_init.h - set TrustZone up and start the Non-secure program
 *
 * Boot order (see main.c):
 *   tz_secure_init()              SAU + run-time boundaries + FPU for NS
 *   tz_sram_nsc_window()          optional SRAM NSC (RA8, SAU region 4)
 *   tz_route_faults_to_nonsecure()
 *   tz_enter_nonsecure()          jump to test_ns, never returns
 * ======================================================================== */
#ifndef TZ_SECURE_INIT_H
#define TZ_SECURE_INIT_H

#include <stdint.h>

void tz_secure_init(void);
void tz_sram_nsc_window(void);
void tz_route_faults_to_nonsecure(void);
void tz_enter_nonsecure(void) __attribute__((noreturn));

uint32_t tz_faults_routed_to_ns(void);   /* 1 = BusFault/HardFault go to test_ns */
uint32_t tz_code_nsc_ok(void);           /* NSC window configured AND used        */

/* Called by the first gateway: stops the "NS start-up hung" watchdog. */
void tz_ns_mark_started(void);

#endif    /* TZ_SECURE_INIT_H */
