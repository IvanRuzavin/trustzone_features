/* ===========================================================================
 * tz_map_tests.h - "is the chip partitioned the way the build expects?"
 *
 * For every region: one screen with the S / NSC / NS split, then one screen
 * with the hardware check:
 *   - boundary register on the chip == value from the build
 *   - the first Non-secure address really is Non-secure (Arm TT instruction)
 *   - Code Flash only: the NSC gateway window is set up and was used
 * ======================================================================== */
#ifndef TZ_MAP_TESTS_H
#define TZ_MAP_TESTS_H

void tz_map_tests_run(void);

#endif    /* TZ_MAP_TESTS_H */
