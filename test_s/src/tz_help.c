/* ===========================================================================
 * tz_help.c - "what went wrong and how to fix it" pages
 * ======================================================================== */
#include "tz_help.h"
#include "tz_status.h"
#include "ui/board_io.h"
#include "mcu.h"

#define HELP_MAX_LINES  12U
#define HELP_MAX_PAGES  8U
#define HELP_LINE_Y0    30U
#define HELP_LINE_H     17U
#define HELP_PAGE_MS    7000U

struct help_page
{
    const char *title;
    uint16_t bg;
    uint16_t title_color;
    uint8_t n;
    char s[HELP_MAX_LINES][TEXT_COLS + 1U];
    uint16_t c[HELP_MAX_LINES];
};

static help_page_t pages[HELP_MAX_PAGES];
static uint32_t page_count;

void help_reset(void)
{
    page_count = 0U;
}

help_page_t *help_page(const char *title, uint16_t bg)
{
    help_page_t *p = &pages[(page_count < HELP_MAX_PAGES) ? page_count++ : (HELP_MAX_PAGES - 1U)];
    p->title = title;
    p->bg = bg;
    p->title_color = (bg == UI_BG) ? UI_TITLE : UI_TEXT;
    p->n = 0U;
    return p;
}

char *help_line(help_page_t *p, uint16_t color)
{
    if (p->n >= HELP_MAX_LINES) return p->s[HELP_MAX_LINES - 1U];
    p->c[p->n] = color;
    p->s[p->n][0] = '\0';
    return p->s[p->n++];
}

void help_add(help_page_t *p, uint16_t color, const char *s)
{
    text_cat(help_line(p, color), s);
}

void help_add_hex(help_page_t *p, uint16_t color, const char *label, uint32_t v)
{
    char *l = help_line(p, color);
    text_cat(l, label);
    text_hex(l, v);
}

void help_add_rebuild_steps(help_page_t *p, uint32_t first_step)
{
    static const char *const steps[] =
    {
        " DELETE build-* FOLDER", " BUILD test_s + test_ns", " FLASH BOTH IMAGES", " POWER-CYCLE THE BOARD"
    };
    for (uint32_t i = 0U; i < 4U; ++i)
    {
        char *l = help_line(p, UI_TEXT);
        text_u32(l, first_step + i);
        text_cat(l, steps[i]);
        if (i == 2U)
        {
            help_add(p, UI_DIM, "  (test_s, THEN test_ns)");
        }
    }
}

void help_add_alignment(help_page_t *p, const char *name, uint32_t bytes, uint32_t granule)
{
    uint32_t lo = bytes - (bytes % granule);
    char *l;

    l = help_line(p, UI_WARN);
    text_cat(l, name);
    text_cat(l, " = ");
    text_size(l, bytes);
    l = help_line(p, UI_TEXT);
    text_cat(l, " MUST BE N x ");
    text_size(l, granule);
    l = help_line(p, UI_OK);
    text_cat(l, " USE ");
    text_size(l, lo);
    text_cat(l, " OR ");
    text_size(l, lo + granule);
}

static void help_draw(const help_page_t *p, uint32_t index)
{
    ui_clear(p->bg);
    ui_text_xy(4U, 6U, p->title, p->title_color);
    if (page_count > 1U)
    {
        char pg[8] = {0};                       /* "2/3" in the top-right corner */
        text_u32(pg, index + 1U);
        text_cat(pg, "/");
        text_u32(pg, page_count);
        ui_text_xy(204U, 6U, pg, UI_DIM);
    }
    for (uint32_t i = 0U; i < p->n; ++i)
    {
        ui_text_xy(4U, (uint16_t) (HELP_LINE_Y0 + (i * HELP_LINE_H)), p->s[i], p->c[i]);
    }
}

void help_show_forever(uint32_t error_code)
{
    __disable_irq();
    SysTick->CTRL = 0U;
    tz_demo_status.error_code = error_code;
    led_status_set(0U);

    for (;;)
    {
        for (uint32_t i = 0U; i < page_count; ++i)
        {
            uint32_t shown_ms = 0U;
            help_draw(&pages[i], i);
            do
            {
                led_blink_code(error_code);
                shown_ms += (error_code * 500U) + 1500U;
            } while (shown_ms < HELP_PAGE_MS);
        }
        if (page_count == 0U) led_blink_code(error_code);
    }
}
