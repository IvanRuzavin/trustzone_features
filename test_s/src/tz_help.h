/* ===========================================================================
 * tz_help.h - "what went wrong and how to fix it" pages
 *
 * When something is wrong the demo builds up to 8 pages of 12 lines each,
 * then shows them in a loop forever while the error LED blinks the code:
 *
 *   help_reset();
 *   p = help_page("BOUNDARY != BUILD", UI_BAD);      red page: the problem
 *   help_add(p, UI_TEXT, "CHIP IDAU DIFFERS ...");
 *   p = help_page("FIX: ...", UI_BG);                black page: the fix
 *   ...
 *   help_show_forever(TZ_ERR_BOUNDARY);
 * ======================================================================== */
#ifndef TZ_HELP_H
#define TZ_HELP_H

#include <stdint.h>
#include "ui/display.h"
#include "ui/text_fmt.h"

typedef struct help_page help_page_t;

void help_reset(void);
help_page_t *help_page(const char *title, uint16_t bg);
char *help_line(help_page_t *p, uint16_t color);          /* empty line to fill */
void help_add(help_page_t *p, uint16_t color, const char *s);
void help_add_hex(help_page_t *p, uint16_t color, const char *label, uint32_t v);

/* Common blocks */
void help_add_rebuild_steps(help_page_t *p, uint32_t first_step);
void help_add_alignment(help_page_t *p, const char *name, uint32_t bytes, uint32_t granule);

void help_show_forever(uint32_t error_code) __attribute__((noreturn));

#endif    /* TZ_HELP_H */
