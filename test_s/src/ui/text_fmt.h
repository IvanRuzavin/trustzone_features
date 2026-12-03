/* ===========================================================================
 * text_fmt.h - tiny string builders for one display line (no printf)
 *
 * A line holds at most TEXT_COLS characters: the 240 px display shows
 * 30 columns of the 8x16 font, and we keep a small margin.
 *
 *   char line[TEXT_COLS + 1] = {0};
 *   text_cat(line, "CODE ");  text_size(line, 0x88000);   ->  "CODE 544KB"
 * ======================================================================== */
#ifndef TEXT_FMT_H
#define TEXT_FMT_H

#include <stdint.h>

#define TEXT_COLS 25U

void text_cat(char *dst, const char *s);        /* append a string          */
void text_u32(char *dst, uint32_t v);           /* append decimal           */
void text_hex(char *dst, uint32_t v);           /* append 0x12345678        */
void text_size(char *dst, uint32_t bytes);      /* append "544KB" or "100B" */
void text_pad(char *dst, uint32_t col);         /* pad with spaces to col   */

#endif    /* TEXT_FMT_H */
