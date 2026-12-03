/* ===========================================================================
 * tz_preflight.h - check the setup BEFORE starting the Non-secure program
 *
 * Four checks, in order. The first one that fails shows its help pages
 * forever (and blinks its error code); nothing else runs.
 *
 *   1. Partition sizes are multiples of the IDAU granules   -> error 1
 *   2. The NS start address really is Non-secure            -> error 2
 *   3. The chip's boundary equals the build's partition     -> error 3
 *   4. test_ns is actually flashed                          -> error 4
 * ======================================================================== */
#ifndef TZ_PREFLIGHT_H
#define TZ_PREFLIGHT_H

void tz_preflight(void);

#endif    /* TZ_PREFLIGHT_H */
