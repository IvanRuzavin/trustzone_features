/* ===========================================================================
 * display.h - drawing on the IPS Display 2 Click (240 x 240, 8x16 font)
 *
 * Boards without mikroBUS (or with TZ_DEMO_NO_DISPLAY) still compile and
 * run: drawing becomes a no-op and every text line goes to tz_demo_log.
 *
 * Colours mean the same on every screen:
 *   UI_SECURE (green)  UI_NSC (yellow)  UI_NONSECURE (red)
 * ======================================================================== */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>
#include "mcu.h"           /* must come before any mikroSDK header */
#include "board/board.h"
#include "ipsdisplay2.h"

#if defined(MIKROBUS_1) && !defined(TZ_DEMO_NO_DISPLAY)
#define TZ_HAS_DISPLAY  1
#else
#define TZ_HAS_DISPLAY  0
#endif

#define UI_SECURE       IPSDISPLAY2_COLOR_LIME
#define UI_NSC          IPSDISPLAY2_COLOR_YELLOW
#define UI_NONSECURE    IPSDISPLAY2_COLOR_RED
#define UI_TITLE        IPSDISPLAY2_COLOR_CYAN
#define UI_TEXT         IPSDISPLAY2_COLOR_WHITE
#define UI_DIM          IPSDISPLAY2_COLOR_SILVER
#define UI_OK           IPSDISPLAY2_COLOR_LIME
#define UI_WARN         IPSDISPLAY2_COLOR_YELLOW
#define UI_BAD          IPSDISPLAY2_COLOR_RED
#define UI_BG           IPSDISPLAY2_COLOR_BLACK

/* Sizes of one region split into its three parts. */
typedef struct
{
    uint32_t s_only;    /* Secure only        (green)  */
    uint32_t nsc;       /* Non-secure callable (yellow) */
    uint32_t ns;        /* Non-secure          (red)    */
} tz_parts_t;

uint32_t display_init(void);                    /* 1 = display found      */
void ui_clear(uint16_t bg);
void ui_text(uint16_t y, const char *s, uint16_t color);
void ui_text_xy(uint16_t x, uint16_t y, const char *s, uint16_t color);
void ui_size_line(uint16_t y, const char *label, uint32_t bytes, uint16_t color);
void ui_count_line(uint16_t y, const char *label, uint32_t value, uint16_t color);
void ui_hex_line(uint16_t y, const char *label, uint32_t value, uint16_t color);

/* Green / yellow / red bar. probe_offset draws an arrow above it. */
void ui_partition_bar(tz_parts_t p, uint16_t y, uint16_t h,
                      uint32_t probe_offset, uint32_t show_probe);
void ui_partition_bar_with_legend(tz_parts_t p);

#endif    /* DISPLAY_H */
