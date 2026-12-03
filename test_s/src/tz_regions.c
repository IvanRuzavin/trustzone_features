/* ===========================================================================
 * tz_regions.c - builds the region table from the family + NECTO partition
 * ======================================================================== */
#include "tz_regions.h"
#include "tz_family.h"
#include "ui/text_fmt.h"

tz_region_t tz_regions[TZ_MAX_REGIONS];
uint32_t tz_region_count;

static uint32_t overlap_len(uint32_t a0, uint32_t a1, uint32_t b0, uint32_t b1)
{
    uint32_t lo = (a0 > b0) ? a0 : b0;
    uint32_t hi = (a1 < b1) ? a1 : b1;
    return (hi > lo) ? (hi - lo) : 0U;
}

static tz_region_t *region_add(const char *name, const char *short_name, const char *access_name,
                               uint32_t kind, uint32_t s_base, uint32_t size)
{
    tz_region_t *r = &tz_regions[(tz_region_count < TZ_MAX_REGIONS) ? tz_region_count++
                                                                   : (TZ_MAX_REGIONS - 1U)];
    *r = (tz_region_t) {0};
    r->name = name;
    r->short_name = short_name;
    r->access_name = access_name;
    r->kind = kind;
    r->s_base = s_base;
    r->size = size;
    return r;
}

/* Split a bank that covers [bank_off, bank_off + size) of a memory whose
 * Secure part is [0, s_total) and whose NSC is the top `nsc` bytes of it. */
static void region_split(tz_region_t *r, uint32_t bank_off, uint32_t s_total, uint32_t nsc)
{
    uint32_t bank_end = bank_off + r->size;
    uint32_t s_only_end = (s_total > nsc) ? (s_total - nsc) : 0U;
    r->s_only = overlap_len(bank_off, bank_end, 0U, s_only_end);
    r->nsc = overlap_len(bank_off, bank_end, s_only_end, s_total);
    r->ns = r->size - r->s_only - r->nsc;
}

static void boundary_register(tz_region_t *r, uint32_t addr, uint32_t mask, uint32_t expected)
{
    r->reg_addr = addr;
    r->reg_mask = mask;
    r->reg_expected = expected;
}

void tz_regions_init(void)
{
    tz_region_t *r;
    uint32_t sz;

    tz_region_count = 0U;

    /* --- Code Flash: Secure | NSC | Non-secure --------------------------- */
    sz = TZ_GUI_CODE_S_ALLOC_BYTES + TZ_GUI_CODE_NS_BYTES;
    if (sz < TZ_CODE_S_TOTAL) sz = TZ_CODE_S_TOTAL;
    r = region_add("CODE FLASH", "CODE", "CODE FLASH ACCESS", TZ_KIND_CODE, TZ_CODE_S_BASE, sz);
    region_split(r, 0U, TZ_CODE_S_TOTAL,
                 (TZ_CODE_NSC_BYTES < TZ_CODE_S_TOTAL) ? TZ_CODE_NSC_BYTES : TZ_CODE_S_TOTAL);
    boundary_register(r, TZ_REG_CFS_ADDR, TZ_REG_CFS_MASK, TZ_EXP_CFS);

    /* --- Data Flash: Secure | Non-secure ----------------------------------- */
    sz = TZ_GUI_DFLASH_S_BYTES + TZ_GUI_DFLASH_NS_BYTES;
    if (sz < TZ_EXP_DFS) sz = TZ_EXP_DFS;
    r = region_add("DATA FLASH", "DATA", "DATA FLASH ACCESS", TZ_KIND_DFLASH, TZ_DFLASH_S_BASE, sz);
    region_split(r, 0U, TZ_EXP_DFS, 0U);
    boundary_register(r, TZ_REG_DFS_ADDR, TZ_REG_DFS_MASK, TZ_EXP_DFS);

    /* --- SRAM --------------------------------------------------------------- */
    sz = TZ_GUI_SRAM_S_ALLOC_BYTES + TZ_GUI_SRAM_NS_BYTES;
#if TZ_FAMILY_RA8
    {
        /* RA8 has two SRAM banks with one boundary register each. Offsets are
         * from TZ_SRAM_S_BASE; the MCU's SRAM may start later (RA8E1/RA8E2). */
        const uint32_t start = TZ_SRAM_START - TZ_SRAM_S_BASE;
        const uint32_t end = start + sz;
        const uint32_t s_total = TZ_SRAM_S_TOTAL_OFFSET;      /* Secure + NSC end */

        if (start < TZ_SRAM0_SIZE)
        {
            r = region_add("SRAM0", "SRAM0", "SRAM0 ACCESS", TZ_KIND_SRAM,
                           TZ_SRAM_START, TZ_SRAM0_SIZE - start);
            region_split(r, start, s_total, TZ_GUI_SRAM_NSC_BYTES);
            boundary_register(r, TZ_REG_SRAM0_ADDR, TZ_REG_SRAM_MASK, TZ_EXP_SRAM0);
        }
        if (end > TZ_SRAM0_SIZE)
        {
            r = region_add("SRAM1", "SRAM1", "SRAM1 ACCESS", TZ_KIND_SRAM,
                           TZ_SRAM_S_BASE + TZ_SRAM0_SIZE, end - TZ_SRAM0_SIZE);
            region_split(r, TZ_SRAM0_SIZE, s_total, TZ_GUI_SRAM_NSC_BYTES);
            boundary_register(r, TZ_REG_SRAM1_ADDR, TZ_REG_SRAM_MASK, TZ_EXP_SRAM1);
        }
    }
#if TZ_HAS_STANDBY_SRAM
    r = region_add("STANDBY SRAM", "STBY", "STANDBY ACCESS", TZ_KIND_STBY, TZ_STBY_S_BASE, TZ_STBY_SIZE);
    region_split(r, 0U, (TZ_EXP_STBY < TZ_STBY_SIZE) ? TZ_EXP_STBY : TZ_STBY_SIZE, 0U);
    boundary_register(r, TZ_REG_STBY_ADDR, TZ_REG_STBY_MASK, TZ_EXP_STBY);
#endif
#else
    if (sz < TZ_EXP_SRAM0) sz = TZ_EXP_SRAM0;
    r = region_add("SRAM", "SRAM", "SRAM ACCESS", TZ_KIND_SRAM, TZ_SRAM_S_BASE, sz);
    region_split(r, 0U, TZ_EXP_SRAM0, TZ_GUI_SRAM_NSC_BYTES);
    boundary_register(r, TZ_REG_SRAM0_ADDR, TZ_REG_SRAM_MASK, TZ_EXP_SRAM0);
#endif
}

uint32_t tz_region_actual(const tz_region_t *r)
{
    return (r->reg_addr != 0U) ? (TZ_REG(r->reg_addr) & r->reg_mask) : 0U;
}

tz_parts_t tz_region_parts(const tz_region_t *r)
{
    tz_parts_t p = {r->s_only, r->nsc, r->ns};
    return p;
}

uint32_t tz_alias_ns(uint32_t secure_address)
{
    return secure_address | TZ_NS_OFFSET;
}

/* ---------------------------------------------------------------------------
 * The boundary in rfp-cli terms:
 *   rfp-cli -fo boundary <CodeS>,<CodeNSC>,<DataS>,<SramS>,<SramNSC>   (KB)
 *
 * RA4/RA6: <CodeS>/<SramS> EXCLUDE the NSC part   e.g. EK-RA6M4 "512,32,4,128,0"
 * RA8:     <CodeS> INCLUDES the NSC window; the chip ignores the NSC and SRAM
 *          slots (NSC comes from the SAU, SRAM is set at boot), so they
 *          read back as 0                     e.g. EK-RA8M1 "1024,0,2,0,0"
 * ------------------------------------------------------------------------ */
uint32_t tz_exp_cf_nsc_start(void)
{
    return (TZ_CODE_S_TOTAL > TZ_CODE_NSC_BYTES) ? (TZ_CODE_S_TOTAL - TZ_CODE_NSC_BYTES) : 0U;
}

#if !TZ_FAMILY_RA8
uint32_t tz_exp_sram_nsc_start(void)
{
    return (TZ_EXP_SRAM0 > TZ_GUI_SRAM_NSC_BYTES) ? (TZ_EXP_SRAM0 - TZ_GUI_SRAM_NSC_BYTES) : 0U;
}
#endif

static void rfp_append(char *dst, uint32_t code_s, uint32_t code_nsc,
                       uint32_t data_s, uint32_t sram_s, uint32_t sram_nsc)
{
    text_u32(dst, code_s / 1024U);   text_cat(dst, ",");
    text_u32(dst, code_nsc / 1024U); text_cat(dst, ",");
    text_u32(dst, data_s / 1024U);   text_cat(dst, ",");
    text_u32(dst, sram_s / 1024U);   text_cat(dst, ",");
    text_u32(dst, sram_nsc / 1024U);
}

void tz_rfp_boundary_build(char *dst)
{
#if TZ_FAMILY_RA8
    rfp_append(dst, TZ_EXP_CFS, 0U, TZ_EXP_DFS, 0U, 0U);
#else
    rfp_append(dst, tz_exp_cf_nsc_start(), TZ_EXP_CFS - tz_exp_cf_nsc_start(), TZ_EXP_DFS,
               tz_exp_sram_nsc_start(), TZ_EXP_SRAM0 - tz_exp_sram_nsc_start());
#endif
}

void tz_rfp_boundary_board(char *dst)
{
    uint32_t cfs = TZ_REG(TZ_REG_CFS_ADDR) & TZ_REG_CFS_MASK;
    uint32_t dfs = TZ_REG(TZ_REG_DFS_ADDR) & TZ_REG_DFS_MASK;
#if TZ_FAMILY_RA8
    rfp_append(dst, cfs, 0U, dfs, 0U, 0U);
#else
    uint32_t cfb = TZ_REG(TZ_REG_CFNSC_ADDR) & TZ_REG_CFNSC_MASK;
    uint32_t ssa = TZ_REG(TZ_REG_SRAM0_ADDR) & TZ_REG_SRAM_MASK;
    uint32_t ssb = TZ_REG(TZ_REG_SRAMNSC_ADDR) & TZ_REG_SRAMNSC_MASK;
    rfp_append(dst, cfb, (cfs > cfb) ? (cfs - cfb) : 0U, dfs, ssb, (ssa > ssb) ? (ssa - ssb) : 0U);
#endif
}
