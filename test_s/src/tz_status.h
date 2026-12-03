/* ===========================================================================
 * tz_status.h - demo progress you can read in the debugger
 *
 * Add `tz_demo_status` and `tz_demo_log` to the NECTO watch window. This is
 * the only output on boards without a display.
 * ======================================================================== */
#ifndef TZ_STATUS_H
#define TZ_STATUS_H

#include <stdint.h>

/* Error codes: shown on screen and blinked N times on the error LED. */
enum
{
    TZ_ERR_NONE      = 0,
    TZ_ERR_PARTITION = 1,   /* partition sizes not on IDAU granules            */
    TZ_ERR_CORE_INIT = 2,   /* NS start still Secure although boundary matches */
    TZ_ERR_BOUNDARY  = 3,   /* chip boundary differs from the build            */
    TZ_ERR_NS_IMAGE  = 4,   /* test_ns not flashed                             */
    TZ_ERR_FAULT     = 5,   /* unexpected fault                                */
    TZ_ERR_ACCESS    = 6,   /* an attack read or changed Secure data           */
    TZ_ERR_MAP       = 7,   /* a memory-map check failed (nothing leaked)      */
    TZ_ERR_NS_HUNG   = 8    /* test_ns never called its first gateway          */
};

/* Demo stages (tz_demo_status.stage). */
enum
{
    TZ_STAGE_BOOT = 1, TZ_STAGE_NS_RUNNING, TZ_STAGE_MAPS, TZ_STAGE_ATTACKS, TZ_STAGE_DONE
};

typedef struct
{
    uint32_t family_ra8;      /* 1 = RA8, 0 = RA4/RA6                       */
    uint32_t has_display;
    uint32_t core_tz_init;    /* 1 = the core start-up already set up TZ    */
    uint32_t stage;           /* TZ_STAGE_*                                 */
    uint32_t error_code;      /* TZ_ERR_*                                   */
    uint32_t map_tests;
    uint32_t map_passed;
    uint32_t access_tests;
    uint32_t access_passed;
    uint32_t fault_status;
    uint32_t fault_address;
    uint32_t fault_ns_pc;     /* test_ns PC / LR when a fault came from it */
    uint32_t fault_ns_lr;
} tz_demo_status_t;

#define TZ_LOG_LINES 24U
#define TZ_LOG_COLS  28U

extern volatile tz_demo_status_t tz_demo_status;
extern char tz_demo_log[TZ_LOG_LINES][TZ_LOG_COLS];   /* last 24 screen lines */
extern volatile uint32_t tz_demo_log_next;

void tz_log_line(const char *s);

#endif    /* TZ_STATUS_H */
