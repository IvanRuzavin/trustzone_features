/* ===========================================================================
 * tz_preflight.c - check the setup BEFORE starting the Non-secure program
 * ======================================================================== */
#include <arm_cmse.h>
#include "tz_preflight.h"
#include "tz_family.h"
#include "tz_regions.h"
#include "tz_help.h"
#include "tz_status.h"

/* --------------------------------------------------------------------------
 * 1. Partition sizes on IDAU granules (Code 32 KB, Data 1 KB, SRAM 8 KB)
 * ----------------------------------------------------------------------- */
static uint32_t check_granules(void)
{
#ifdef BSP_TZ_CFG_FLASH_S_SIZE
    uint32_t cf_s = BSP_TZ_CFG_FLASH_S_SIZE;
#else
    uint32_t cf_s = TZ_GUI_CODE_S_ALLOC_BYTES;
#endif
#ifdef BSP_TZ_CFG_DFLASH_S_SIZE
    uint32_t df_s = BSP_TZ_CFG_DFLASH_S_SIZE;
#else
    uint32_t df_s = TZ_GUI_DFLASH_S_BYTES;
#endif
#ifdef BSP_TZ_CFG_SRAM_BOUNDARY
    uint32_t sram_s = BSP_TZ_CFG_SRAM_BOUNDARY - TZ_SRAM_S_BASE;
#else
    uint32_t sram_s = TZ_GUI_SRAM_S_ALLOC_BYTES;
#endif
    uint32_t cf_bad = (cf_s % TZ_CF_GRANULE) != 0U;
    uint32_t df_bad = (df_s % TZ_DF_GRANULE) != 0U;
    uint32_t sram_bad = (sram_s % TZ_SRAM_GRANULE) != 0U;
    help_page_t *p;

    if (!cf_bad && !df_bad && !sram_bad) return TZ_ERR_NONE;

    p = help_page("PARTITION NOT ALIGNED", UI_BAD);
    help_add(p, UI_TEXT, "TRUSTZONE SIZES ARE NOT");
    help_add(p, UI_TEXT, "ON IDAU BOUNDARIES:");
    if (cf_bad)   help_add_alignment(p, "CODE FLASH S", cf_s, TZ_CF_GRANULE);
    if (df_bad)   help_add_alignment(p, "DATA FLASH S", df_s, TZ_DF_GRANULE);
    if (sram_bad) help_add_alignment(p, "SRAM S", sram_s, TZ_SRAM_GRANULE);

    p = help_page("FIX: SET PARTITION", UI_BG);
    help_add(p, UI_WARN, "IN NECTO:");
    help_add(p, UI_TEXT, "1 OPEN THE PROJECT SETUP");
    help_add(p, UI_TEXT, "2 MCU SETTINGS >");
    help_add(p, UI_TEXT, "  TrustZone TAB");
    help_add(p, UI_TEXT, "3 SET SIZES, PRESS SAVE");
    help_add_rebuild_steps(p, 4U);
    return TZ_ERR_PARTITION;
}

/* --------------------------------------------------------------------------
 * 2. The NS image start must be Non-secure once SAU/IDAU are set up.
 *    (Only meaningful when the chip boundary itself matches - check 3.)
 * ----------------------------------------------------------------------- */
static uint32_t check_ns_start(void)
{
    cmse_address_info_t tt = cmse_TT((void *) (uintptr_t) NS_VECTOR_ALIAS);
    uint32_t boundary_ok = (tz_region_actual(&tz_regions[0]) == tz_regions[0].reg_expected);
    help_page_t *p;

    if (!(tt.flags.secure && boundary_ok)) return TZ_ERR_NONE;

    p = help_page("NS START IS SECURE", UI_BAD);
    help_add_hex(p, UI_WARN, "NS VECTOR ", NS_VECTOR_ALIAS);
    help_add_hex(p, UI_TEXT, "TT        ", tt.value);
    help_add_hex(p, UI_TEXT, "SAU CTRL  ", *(volatile uint32_t *) 0xE000EDD0UL);
    help_add(p, UI_DIM, "SAU / IDAU MARK THE NS");
    help_add(p, UI_DIM, "IMAGE START AS SECURE.");
    help_add(p, UI_DIM, "CHECK THAT THE CORE IS");
    help_add(p, UI_DIM, "THE LATEST VERSION AND");
    help_add(p, UI_DIM, "test_ns WAS REBUILT.");

    p = help_page("FIX: UPDATE CORE", UI_BG);
    help_add(p, UI_TEXT, "1 INSTALL LATEST RA CORE");
    help_add(p, UI_TEXT, "  + RE-APPLY THE SETUP");
    help_add_rebuild_steps(p, 2U);
    return TZ_ERR_CORE_INIT;
}

/* --------------------------------------------------------------------------
 * 3. Chip boundary == build partition.
 *    RA8 checks Code/Data Flash (SRAM is written at boot by tz_secure_init),
 *    RA4/RA6 check every region plus the two NSC start monitors.
 * ----------------------------------------------------------------------- */
static uint32_t region_is_option_setting(const tz_region_t *r)
{
#if TZ_FAMILY_RA8
    return (r->kind == TZ_KIND_CODE) || (r->kind == TZ_KIND_DFLASH);
#else
    (void) r;
    return 1U;
#endif
}

static void boundary_problem_page(uint32_t mismatch)
{
    help_page_t *p = help_page("BOUNDARY != BUILD", UI_BAD);
    char *l;

    help_add(p, UI_TEXT, "CHIP IDAU DIFFERS FROM");
    help_add(p, UI_TEXT, "THE NECTO PARTITION.");
    help_add(p, UI_DIM, "SECURE   BUILD  BOARD");
    for (uint32_t i = 0U; i < tz_region_count; ++i)
    {
        const tz_region_t *r = &tz_regions[i];
        if (!region_is_option_setting(r)) continue;
        l = help_line(p, (mismatch & (1UL << i)) ? UI_WARN : UI_OK);
        text_cat(l, r->short_name);
        text_pad(l, 9U);
        text_size(l, r->reg_expected);
        text_pad(l, 16U);
        text_size(l, tz_region_actual(r));
    }
    help_add(p, UI_DIM, "rfp-cli boundary (KB):");
    l = help_line(p, UI_OK);
    text_cat(l, "NEED ");
    tz_rfp_boundary_build(l);
    l = help_line(p, UI_WARN);
    text_cat(l, "HAVE ");
    tz_rfp_boundary_board(l);
}

#if TZ_FAMILY_RA8
static void boundary_fix_pages(void)
{
    /* RA8: rfp-cli writes the boundary over SWD - no jumper needed. */
    help_page_t *p = help_page("FIX: PROGRAM BOUNDARY", UI_BG);
    char *l;
    help_add(p, UI_WARN, "OPTION 1, IN NECTO:");
    help_add(p, UI_TEXT, " J-LINK OPTIONS: SET");
    help_add(p, UI_TEXT, " 'rfp-cli path', FLASH");
    help_add(p, UI_TEXT, " AGAIN (LOG SHOWS");
    help_add(p, UI_TEXT, " 'TrustZone IDAU ...')");
    help_add(p, UI_WARN, "OPTION 2, BY HAND:");
    help_add(p, UI_TEXT, "rfp-cli -d RA -t jlink");
    help_add(p, UI_TEXT, " -if swd -p -fo boundary");
    l = help_line(p, UI_OK);
    text_cat(l, " ");
    tz_rfp_boundary_build(l);
    help_add(p, UI_DIM, "THEN POWER-CYCLE.");
}
#else
static void boundary_fix_pages(void)
{
    const uint32_t cfs = TZ_REG(TZ_REG_CFS_ADDR) & TZ_REG_CFS_MASK;
    const uint32_t cfb = TZ_REG(TZ_REG_CFNSC_ADDR) & TZ_REG_CFNSC_MASK;
    const uint32_t ssa = TZ_REG(TZ_REG_SRAM0_ADDR) & TZ_REG_SRAM_MASK;
    const uint32_t ssb = TZ_REG(TZ_REG_SRAMNSC_ADDR) & TZ_REG_SRAMNSC_MASK;
    help_page_t *p;
    char *l;

#if TZ_BOUNDARY_SET_AT_BOOT
    /* No DLM: test_s wrote these registers a moment ago, so they should match. */
    (void) cfs; (void) cfb; (void) ssa; (void) ssb; (void) l;
    p = help_page("FIX: BOUNDARY AT BOOT", UI_BG);
    help_add(p, UI_DIM, "THIS MCU HAS NO DLM: THE");
    help_add(p, UI_DIM, "BOUNDARY IS NOT IN THE");
    help_add(p, UI_DIM, "OPTION BYTES, test_s");
    help_add(p, UI_DIM, "WRITES IT AT EVERY BOOT");
    help_add(p, UI_DIM, "(NO rfp-cli NEEDED).");
    help_add(p, UI_WARN, "THE WRITE DID NOT TAKE:");
    help_add(p, UI_TEXT, "1 CHECK THE PARTITION");
    help_add(p, UI_TEXT, "  GRANULES (32K/1K/8K)");
    help_add(p, UI_TEXT, "2 POWER-CYCLE (A RESET");
    help_add(p, UI_TEXT, "  MAY KEEP OLD VALUES)");
    return;
#endif

    /* FIX A: RA4/RA6 accept the boundary only in serial boot mode. */
    p = help_page("FIX A: PROGRAM CHIP", UI_BG);
    help_add(p, UI_DIM, "RA4/RA6: ONLY IN BOOT");
    help_add(p, UI_DIM, "MODE, NOT OVER SWD:");
    help_add(p, UI_TEXT, "1 UNPLUG, FIT THE BOOT");
    help_add(p, UI_TEXT, "  (MD) JUMPER, PLUG IN");
    help_add(p, UI_WARN, "2 RUN ON THE PC:");
    help_add(p, UI_TEXT, "rfp-cli -d RA -t jlink");
    help_add(p, UI_TEXT, " -if uart -p -fo boundary");
    l = help_line(p, UI_OK);
    text_cat(l, " ");
    tz_rfp_boundary_build(l);
    help_add(p, UI_TEXT, "3 UNPLUG, REMOVE THE");
    help_add(p, UI_TEXT, "  JUMPER, PLUG IN AGAIN");

    if (cfs >= tz_regions[0].size)
    {
        /* CFSAMONA beyond the end of flash: factory / erased state. */
        p = help_page("CHIP IS ALL SECURE", UI_BAD);
        help_add(p, UI_TEXT, "THE WHOLE CHIP IS STILL");
        help_add(p, UI_TEXT, "SECURE (FACTORY STATE");
        help_add(p, UI_TEXT, "OR AFTER CHIP ERASE).");
        help_add(p, UI_TEXT, "THERE IS NO NON-SECURE");
        help_add(p, UI_TEXT, "MEMORY FOR test_ns.");
        help_add(p, UI_WARN, "PROGRAM THE BOUNDARY");
        help_add(p, UI_WARN, "ONCE (FIX A). IT STAYS");
        help_add(p, UI_WARN, "ACROSS NORMAL FLASHING.");
        return;
    }

    /* FIX B: keep the chip, change NECTO to match it. */
    p = help_page("FIX B: MATCH NECTO", UI_BG);
    help_add(p, UI_DIM, "OR KEEP THE CHIP AS IS");
    help_add(p, UI_DIM, "AND SET IN NECTO MCU");
    help_add(p, UI_DIM, "SETTINGS > TrustZone:");
    l = help_line(p, UI_OK); text_cat(l, "CODE SECURE ");   text_size(l, cfs);
    l = help_line(p, UI_OK); text_cat(l, " OF WHICH NSC "); text_size(l, (cfs > cfb) ? (cfs - cfb) : 0U);
    l = help_line(p, UI_OK); text_cat(l, "DATA SECURE ");   text_size(l, TZ_REG(TZ_REG_DFS_ADDR) & TZ_REG_DFS_MASK);
    l = help_line(p, UI_OK); text_cat(l, "SRAM SECURE ");   text_size(l, ssa);
    l = help_line(p, UI_OK); text_cat(l, " OF WHICH NSC "); text_size(l, (ssa > ssb) ? (ssa - ssb) : 0U);
    help_add(p, UI_TEXT, "SAVE, REBUILD BOTH,");
    help_add(p, UI_TEXT, "FLASH BOTH, RESET.");
}
#endif

static uint32_t check_boundary(void)
{
    uint32_t mismatch = 0U;
    uint32_t nsc_bad = 0U;

    for (uint32_t i = 0U; i < tz_region_count; ++i)
    {
        const tz_region_t *r = &tz_regions[i];
        if (region_is_option_setting(r) && (tz_region_actual(r) != r->reg_expected))
        {
            mismatch |= (1UL << i);
        }
    }
#if !TZ_FAMILY_RA8
    nsc_bad = ((TZ_REG(TZ_REG_CFNSC_ADDR) & TZ_REG_CFNSC_MASK) != tz_exp_cf_nsc_start()) ||
              ((TZ_REG(TZ_REG_SRAMNSC_ADDR) & TZ_REG_SRAMNSC_MASK) != tz_exp_sram_nsc_start());
#endif
    if ((mismatch == 0U) && !nsc_bad) return TZ_ERR_NONE;

    boundary_problem_page(mismatch);
    boundary_fix_pages();
    return TZ_ERR_BOUNDARY;
}

/* --------------------------------------------------------------------------
 * 4. test_ns flashed? Erased flash reads 0xFFFFFFFF.
 * ----------------------------------------------------------------------- */
static uint32_t check_ns_image(void)
{
    const uint32_t *vt = (const uint32_t *) (uintptr_t) NS_VECTOR_ALIAS;
    help_page_t *p;

    if (!((vt[0] == 0xFFFFFFFFUL) && (vt[1] == 0xFFFFFFFFUL))) return TZ_ERR_NONE;

    p = help_page("NS IMAGE NOT FLASHED", UI_BAD);
    help_add(p, UI_TEXT, "NOTHING IS PROGRAMMED AT");
    help_add(p, UI_TEXT, "THE NON-SECURE START:");
    help_add_hex(p, UI_WARN, " ", NS_VECTOR_ALIAS);
    help_add(p, UI_TEXT, "ONLY test_s WAS FLASHED.");
    help_add(p, UI_WARN, "FIX IN NECTO:");
    help_add(p, UI_TEXT, "1 SET test_ns AS ACTIVE");
    help_add(p, UI_TEXT, "  TARGET AND FLASH IT");
    help_add(p, UI_TEXT, "  (SECTOR ERASE ONLY!)");
    help_add(p, UI_TEXT, "2 RESET THE BOARD");
    return TZ_ERR_NS_IMAGE;
}

void tz_preflight(void)
{
    uint32_t err;

    help_reset();
    err = check_granules();
    if (err == TZ_ERR_NONE) err = check_ns_start();
    if (err == TZ_ERR_NONE) err = check_boundary();
    if (err == TZ_ERR_NONE) err = check_ns_image();

    if (err != TZ_ERR_NONE)
    {
        help_show_forever(err);
    }
}
