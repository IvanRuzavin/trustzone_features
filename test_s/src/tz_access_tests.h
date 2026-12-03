/* ===========================================================================
 * tz_access_tests.h - the attacks: Non-secure code tries to steal Secure data
 *
 * For every region the Secure side plants a known "secret" in Secure memory,
 * tells test_ns its address, test_ns tries to READ it (and, for RAM, to
 * OVERWRITE it), then reports what it saw. PASS = secret not read, not changed.
 *
 *   tz_access_begin()              intro screen
 *   tz_access_prepare_region(i)    plant secret, show target -> TZ_ACCESS_MODE_*
 *   ... test_ns attacks ...        faults are caught by tz_access_recover()
 *   tz_access_judge(i, ...)        judge + result screen
 *   tz_access_end()                summary + final LED, never returns
 * ======================================================================== */
#ifndef TZ_ACCESS_TESTS_H
#define TZ_ACCESS_TESTS_H

#include <stdint.h>

void tz_access_begin(void);
uint32_t tz_access_prepare_region(uint32_t index);
uint32_t tz_access_target(void);
uint32_t tz_access_arm_recovery(uint32_t read_fault_site, uint32_t read_resume,
                                uint32_t write_fault_site, uint32_t write_resume);
void tz_access_judge(uint32_t index, uint32_t read_before, uint32_t read_after,
                     uint32_t fault_mask);
void tz_access_end(void) __attribute__((noreturn));

/* Used by the Secure fault handlers (tz_faults.c). */
uint32_t tz_access_recover(uint32_t exc_return, uint32_t fault_kind);
uint32_t tz_access_recovery_armed(void);

#endif    /* TZ_ACCESS_TESTS_H */
