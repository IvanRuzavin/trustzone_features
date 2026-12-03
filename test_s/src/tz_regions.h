/* ===========================================================================
 * tz_regions.h - the memory map of this chip, as the demo sees it
 *
 * One entry per memory that TrustZone splits into Secure / NSC / Non-secure:
 *
 *   RA4/RA6 : CODE FLASH, DATA FLASH, SRAM
 *   RA8     : CODE FLASH, DATA FLASH, SRAM0*, SRAM1, STANDBY SRAM*
 *             (* only on MCUs that have them: RA8E1 has no SRAM0,
 *                RA8E1/RA8E2 have no Standby SRAM partition)
 *
 * Each entry knows its sizes (from the NECTO partition) and which hardware
 * register holds its boundary, so the demo can compare build vs. chip.
 * ======================================================================== */
#ifndef TZ_REGIONS_H
#define TZ_REGIONS_H

#include <stdint.h>
#include "tz_family.h"
#include "ui/display.h"

enum { TZ_KIND_CODE = 0, TZ_KIND_DFLASH, TZ_KIND_SRAM, TZ_KIND_STBY };

typedef struct
{
    const char *name;           /* "CODE FLASH"                        */
    const char *short_name;     /* "CODE" (tables, overview screen)    */
    const char *access_name;    /* "CODE FLASH ACCESS" (attack screens)*/
    uint32_t kind;              /* TZ_KIND_*                           */
    uint32_t s_base;            /* Secure address of the region start  */
    uint32_t size;              /* bytes                               */
    uint32_t s_only;            /* Secure-only bytes                   */
    uint32_t nsc;               /* Non-secure callable bytes           */
    uint32_t ns;                /* Non-secure bytes                    */
    uint32_t reg_addr;          /* boundary register (0 = none)        */
    uint32_t reg_mask;
    uint32_t reg_expected;      /* value the build expects in it       */
} tz_region_t;

#define TZ_MAX_REGIONS 5U
extern tz_region_t tz_regions[TZ_MAX_REGIONS];
extern uint32_t tz_region_count;

void tz_regions_init(void);

uint32_t tz_region_actual(const tz_region_t *r);   /* boundary read from the chip */
tz_parts_t tz_region_parts(const tz_region_t *r);
uint32_t tz_alias_ns(uint32_t secure_address);      /* RA8: +0x1000_0000 */

uint32_t tz_exp_cf_nsc_start(void);                 /* expected NSC start in flash */
#if !TZ_FAMILY_RA8
uint32_t tz_exp_sram_nsc_start(void);   /* RA4/RA6 only */
#endif

/* The boundary as rfp-cli writes it: "<CodeS>,<CodeNSC>,<DataS>,<SramS>,<SramNSC>"
 * (KB), appended to dst. "build" = what we need, "board" = what the chip has. */
void tz_rfp_boundary_build(char *dst);
void tz_rfp_boundary_board(char *dst);

#endif    /* TZ_REGIONS_H */
