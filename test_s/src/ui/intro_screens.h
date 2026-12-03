/* ===========================================================================
 * intro_screens.h - the screens shown before any test runs
 *
 *   intro_what_is_trustzone()   S / NSC / NS in plain words      (explainer)
 *   intro_how_demo_works()      the 5 steps of this demo         (explainer)
 *   intro_boot_status()         MCU, board, family, "boundary OK"
 *   intro_partition_overview()  every region of this chip, one bar each
 *
 * The explainer screens can be switched off with TZ_DEMO_EXPLAIN=OFF.
 * ======================================================================== */
#ifndef INTRO_SCREENS_H
#define INTRO_SCREENS_H

void intro_what_is_trustzone(void);
void intro_how_demo_works(void);
void intro_boot_status(void);
void intro_partition_overview(void);

#endif    /* INTRO_SCREENS_H */
