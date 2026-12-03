/* ===========================================================================
 * board_io.h - status LEDs, the "next screen" button and screen timing
 *
 * Pins are picked from the board's board.h, so no board-specific code:
 *   button : TZ_DEMO_NEXT_PIN, else BUTTON1 / BUTTON_1 / BUTTON2
 *   LED A  : TZ_DEMO_WAIT_LED_PIN, else LED1 / LED_1 / LED2  (heartbeat, "all OK")
 *   LED B  : LED2 / LED_2 / LED3                             (error blink code)
 * ======================================================================== */
#ifndef BOARD_IO_H
#define BOARD_IO_H

#include <stdint.h>

void board_io_init(void);

void led_status_set(uint32_t on);      /* LED A                          */
void led_error_set(uint32_t on);       /* LED B (LED A on one-LED boards) */
void led_blink_code(uint32_t blinks);  /* one cycle: N blinks + pause    */

void screen_footer(uint16_t y);        /* "AUTO NEXT" / "PRESS BUTTON"   */
void screen_wait(void);                /* normal screen                  */
void screen_wait_long(void);           /* text-heavy screen (2x time)    */

#endif    /* BOARD_IO_H */
