/* ===========================================================================
 * display.c - drawing on the IPS Display 2 Click
 * ======================================================================== */
#include "display.h"
#include "text_fmt.h"
#include "../tz_status.h"
#include "ipsdisplay2_resources.h"

#ifndef MIKROBUS_POSITION_IPSDISPLAY2
#define MIKROBUS_POSITION_IPSDISPLAY2 MIKROBUS_1
#endif

#define BAR_X  10U
#define BAR_W  220U

#if TZ_HAS_DISPLAY
static ipsdisplay2_t display;
#endif
static uint32_t display_ready;

uint32_t display_init(void)
{
#if TZ_HAS_DISPLAY
    ipsdisplay2_cfg_t cfg;
    ipsdisplay2_cfg_setup(&cfg);
    IPSDISPLAY2_MAP_MIKROBUS(cfg, MIKROBUS_POSITION_IPSDISPLAY2);

    if ((SPI_MASTER_ERROR != ipsdisplay2_init(&display, &cfg)) &&
        (IPSDISPLAY2_ERROR != ipsdisplay2_default_cfg(&display)))
    {
        ipsdisplay2_set_font(&display, IPSDISPLAY2_FONT_8X16);
        display_ready = 1U;
    }
#endif
    return display_ready;
}

void ui_clear(uint16_t bg)
{
#if TZ_HAS_DISPLAY
    if (display_ready) (void) ipsdisplay2_fill_screen(&display, bg);
#else
    (void) bg;
#endif
}

static void ui_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
#if TZ_HAS_DISPLAY
    ipsdisplay2_point_t a = {x0, y0};
    ipsdisplay2_point_t b = {x1, y1};
    if (display_ready) (void) ipsdisplay2_draw_line(&display, a, b, color);
#else
    (void) x0; (void) y0; (void) x1; (void) y1; (void) color;
#endif
}

static void ui_rect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
#if TZ_HAS_DISPLAY
    ipsdisplay2_point_t a = {x0, y0};
    ipsdisplay2_point_t b = {x1, y1};
    if (display_ready) (void) ipsdisplay2_draw_rectangle(&display, a, b, color);
#else
    (void) x0; (void) y0; (void) x1; (void) y1; (void) color;
#endif
}

void ui_text_xy(uint16_t x, uint16_t y, const char *s, uint16_t color)
{
#if TZ_HAS_DISPLAY
    ipsdisplay2_point_t p = {x, y};
    if (display_ready) (void) ipsdisplay2_write_string(&display, p, (uint8_t *) s, color);
#else
    (void) x; (void) y; (void) color;
#endif
    tz_log_line(s);
}

void ui_text(uint16_t y, const char *s, uint16_t color)
{
    ui_text_xy(8U, y, s, color);
}

void ui_size_line(uint16_t y, const char *label, uint32_t bytes, uint16_t color)
{
    char b[TEXT_COLS + 1U] = {0};
    text_cat(b, label);
    text_size(b, bytes);
    ui_text(y, b, color);
}

void ui_count_line(uint16_t y, const char *label, uint32_t value, uint16_t color)
{
    char b[TEXT_COLS + 1U] = {0};
    text_cat(b, label);
    text_u32(b, value);
    ui_text(y, b, color);
}

void ui_hex_line(uint16_t y, const char *label, uint32_t value, uint16_t color)
{
    char b[TEXT_COLS + 1U] = {0};
    text_cat(b, label);
    text_hex(b, value);
    ui_text(y, b, color);
}

/* ---------------------------------------------------------------------------
 * Partition bar:  [ green Secure | yellow NSC | red Non-secure ]
 * ------------------------------------------------------------------------ */
static void fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    for (uint16_t row = 0U; (w != 0U) && (row < h); ++row)
    {
        ui_line(x, (uint16_t) (y + row), (uint16_t) (x + w - 1U), (uint16_t) (y + row), color);
    }
}

static uint16_t scaled_width(uint32_t bytes, uint32_t total)
{
    uint32_t w;
    if ((bytes == 0U) || (total == 0U)) return 0U;
    w = (uint32_t) (((uint64_t) bytes * BAR_W) / total);
    if (w == 0U) w = 1U;          /* keep tiny parts (e.g. NSC) visible */
    if (w > BAR_W) w = BAR_W;
    return (uint16_t) w;
}

void ui_partition_bar(tz_parts_t p, uint16_t y, uint16_t h,
                      uint32_t probe_offset, uint32_t show_probe)
{
#if TZ_HAS_DISPLAY
    uint32_t total = p.s_only + p.nsc + p.ns;
    uint16_t sw = scaled_width(p.s_only, total);
    uint16_t yw = scaled_width(p.nsc, total);
    uint16_t rw;

    if (((uint32_t) sw + yw) > BAR_W) yw = (uint16_t) (BAR_W - sw);
    rw = (uint16_t) (BAR_W - sw - yw);

    fill_rect(BAR_X, y, sw, h, UI_SECURE);
    fill_rect((uint16_t) (BAR_X + sw), y, yw, h, UI_NSC);
    fill_rect((uint16_t) (BAR_X + sw + yw), y, rw, h, UI_NONSECURE);
    ui_rect(BAR_X, y, (uint16_t) (BAR_X + BAR_W - 1U), (uint16_t) (y + h - 1U), UI_TEXT);

    if (show_probe && (total != 0U))
    {
        /* Downward arrow above the bar at the attacked address. */
        uint32_t at = (probe_offset < total) ? probe_offset : (total - 1U);
        uint16_t x = (uint16_t) (BAR_X + (((uint64_t) at * (BAR_W - 1U)) / total));
        uint16_t tip = (uint16_t) (y - 2U);
        ui_line(x, (uint16_t) (y - 18U), x, tip, UI_TEXT);
        ui_line((uint16_t) ((x > 5U) ? (x - 5U) : 0U), (uint16_t) (tip - 6U), x, tip, UI_TEXT);
        ui_line((uint16_t) (x + 5U), (uint16_t) (tip - 6U), x, tip, UI_TEXT);
    }
#else
    (void) p; (void) y; (void) h; (void) probe_offset; (void) show_probe;
#endif
}

void ui_partition_bar_with_legend(tz_parts_t p)
{
    ui_partition_bar(p, 126U, 24U, 0U, 0U);
#if TZ_HAS_DISPLAY
    ui_text_xy(12U, 160U, "S", UI_SECURE);
    ui_text_xy(94U, 160U, "NSC", UI_NSC);
    ui_text_xy(192U, 160U, "NS", UI_NONSECURE);
#endif
}
