/* ===========================================================================
 * tz_faults.h - Secure fault handlers and the "TRUSTZONE VIOLATION" screen
 *
 * A fault caused by one of test_ns's deliberate attacks is expected: the
 * handler repairs test_ns's stack frame so it continues after the attack
 * (see tz_access_tests.c). Any other fault ends in tz_fatal().
 * ======================================================================== */
#ifndef TZ_FAULTS_H
#define TZ_FAULTS_H

#include <stdint.h>

/* Show what happened and how to fix it, blink error 5. Never returns. */
void tz_fatal(const char *name, uint32_t status, uint32_t address) __attribute__((noreturn));

#endif    /* TZ_FAULTS_H */
