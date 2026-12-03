/* ===========================================================================
 * tz_status.c - debugger-visible demo status and a ring log of screen lines
 * ======================================================================== */
#include "tz_status.h"

volatile tz_demo_status_t tz_demo_status;
char tz_demo_log[TZ_LOG_LINES][TZ_LOG_COLS];
volatile uint32_t tz_demo_log_next;

/* Every line drawn on the display is also copied here. */
void tz_log_line(const char *s)
{
    uint32_t i = 0U;
    char *dst = tz_demo_log[tz_demo_log_next % TZ_LOG_LINES];

    while ((s[i] != '\0') && (i < (TZ_LOG_COLS - 1U)))
    {
        dst[i] = s[i];
        ++i;
    }
    dst[i] = '\0';
    tz_demo_log_next = tz_demo_log_next + 1U;
}
