/* ===========================================================================
 * tz_family.h - everything that differs between RA4/RA6 and RA8
 *
 *                 RA4 / RA6                    RA8
 *   CPU           Cortex-M33                   Cortex-M85
 *   Attribution   IDAU only (no SAU regions)   IDAU + 8 SAU regions
 *   NS address    same as Secure address       Secure address + 0x1000_0000
 *   Boundaries    option settings, written     Code/Data Flash: option settings
 *                 by rfp-cli in boot mode      SRAM/Standby: registers set at boot
 *
 * The family comes from NECTO's CORE_NAME via CMake (M85 = RA8).
 * Sizes come from NECTO (core_header.h) or from tz_demo_config.h, which
 * CMake generates from the NECTO partition (.meproject/setup/setup.json).
 * ======================================================================== */
#ifndef TZ_FAMILY_H
#define TZ_FAMILY_H

#include <stdint.h>
#include "mcu.h"           /* must come before core_header.h */
#include "core_header.h"
#include "tz_demo_config.h"

/* TZ_FAMILY_RA8 normally comes from CMake (tz_demo_config.h, from NECTO's
 * CORE_NAME). Fallback: only the Cortex-M85 has Helium (MVE).
 * NOTE: GCC reports Cortex-M85 as __ARM_ARCH_8M_MAIN__, like the Cortex-M33,
 * so the architecture macro alone cannot tell the families apart. */
#ifndef TZ_FAMILY_RA8
#if defined(__ARM_FEATURE_MVE) || (defined(__ARM_ARCH_8_1M_MAIN__) && (__ARM_ARCH_8_1M_MAIN__ == 1))
#define TZ_FAMILY_RA8                 1
#else
#define TZ_FAMILY_RA8                 0
#endif
#endif

/* ---------------------------------------------------------------------------
 * Addresses
 * ------------------------------------------------------------------------ */
#if TZ_FAMILY_RA8
#define TZ_FAMILY_NAME                "RA8 (CORTEX-M85)"
#define TZ_NS_OFFSET                  0x10000000UL   /* NS alias of every region   */
#define TZ_CODE_S_BASE                0x02000000UL
#define TZ_DFLASH_S_BASE              0x27000000UL
#define TZ_SRAM_S_BASE                0x22000000UL
#define TZ_SRAM0_SIZE                 0x00060000UL   /* SRAMSABAR0 covers 0..384 KB */
#define TZ_STBY_S_BASE                0x26000000UL
#define TZ_STBY_SIZE                  0x00000400UL
/* Boundary registers                                                         */
#define TZ_REG_CFS_ADDR               0x40204030UL   /* CFSAMONA    read-only     */
#define TZ_REG_DFS_ADDR               0x40204034UL   /* DFSAMON     read-only     */
#define TZ_REG_SRAM0_ADDR             0x40008400UL   /* SRAMSABAR0  set at boot   */
#define TZ_REG_SRAM1_ADDR             0x40008404UL   /* SRAMSABAR1  set at boot   */
#define TZ_REG_STBY_ADDR              0x40008420UL   /* STBRAMSABAR set at boot   */
#define TZ_REG_STBY_MASK              0x00007F80UL
#else
#define TZ_FAMILY_NAME                "RA4/RA6 (CORTEX-M33)"
#define TZ_NS_OFFSET                  0x00000000UL   /* no Non-secure alias        */
#define TZ_CODE_S_BASE                0x00000000UL
#define TZ_DFLASH_S_BASE              0x08000000UL
#define TZ_SRAM_S_BASE                0x20000000UL
/* Boundary monitors, all read-only (the values live in the option settings) */
#define TZ_REG_CFS_ADDR               0x400E0018UL   /* CFSAMONA: Secure+NSC end   */
#define TZ_REG_CFNSC_ADDR             0x400E001CUL   /* CFSAMONB: NSC start        */
#define TZ_REG_DFS_ADDR               0x400E0020UL   /* DFSAMON                    */
#define TZ_REG_SRAM0_ADDR             0x400E0024UL   /* SSAMONA:  Secure+NSC end   */
#define TZ_REG_SRAMNSC_ADDR           0x400E0028UL   /* SSAMONB:  NSC start        */
#define TZ_REG_CFNSC_MASK             0x00FFFC00UL
#define TZ_REG_SRAMNSC_MASK           0x001FFC00UL
#endif

#define TZ_REG_CFS_MASK               0x00FF8000UL
#define TZ_REG_DFS_MASK               0x0000FC00UL
#define TZ_REG_SRAM_MASK              0x001FE000UL

/* IDAU granules: every boundary must be a multiple of these. */
#define TZ_CF_GRANULE                 0x8000UL       /* 32 KB */
#define TZ_DF_GRANULE                 0x0400UL       /*  1 KB */
#define TZ_SRAM_GRANULE               0x2000UL       /*  8 KB */

#define TZ_REG(addr)                  (*(volatile uint32_t *) (uintptr_t) (addr))

/* RA4E2, RA4T1, RA6E2, RA6T3 have no DLM: their IDAU boundary registers are
 * not option settings but are written by the Secure program at every boot. */
#if !TZ_FAMILY_RA8 && defined(TZ_IDAU_AT_BOOT) && TZ_IDAU_AT_BOOT
#define TZ_BOUNDARY_SET_AT_BOOT       1
#else
#define TZ_BOUNDARY_SET_AT_BOOT       0
#endif

/* Standby SRAM partition exists on RA8D1/M1/T1, not on RA8E1/RA8E2. */
#if TZ_FAMILY_RA8 && defined(TZ_GUI_HAS_STANDBY_SRAM) && TZ_GUI_HAS_STANDBY_SRAM
#define TZ_HAS_STANDBY_SRAM           1
#else
#define TZ_HAS_STANDBY_SRAM           0
#endif

/* First SRAM address of this MCU (RA8E1 starts at SRAM1, RA8E2 inside SRAM0). */
#if defined(TZ_GUI_SRAM_START) && (TZ_GUI_SRAM_START != 0U)
#define TZ_SRAM_START                 (TZ_GUI_SRAM_START & ~TZ_NS_OFFSET)
#else
#define TZ_SRAM_START                 TZ_SRAM_S_BASE
#endif

/* ---------------------------------------------------------------------------
 * The partition, in two flavours:
 *
 *   ..._S_TOTAL : Secure size INCLUDING the NSC window (what NECTO calls
 *                 "Secure"). The NSC window is the top of it; Non-secure
 *                 memory starts right after it.
 *   TZ_EXP_...  : what the IDAU boundary register on the chip must read.
 *
 *   RA4/RA6: CFSAMONA = end of Secure+NSC, CFSAMONB = NSC start.
 *   RA8:     CFSAMONA = end of Secure+NSC. The IDAU has no NSC setting of
 *            its own (rfp-cli ignores the NSC slot): the SAU's NSC region
 *            marks the top of the IDAU-Secure flash as callable. Flash
 *            above the boundary is only reachable at the NS alias.
 * ------------------------------------------------------------------------ */

/* Code Flash NSC window size. */
#ifdef BSP_TZ_CFG_NSC_SIZE
#define TZ_CODE_NSC_BYTES             (BSP_TZ_CFG_NSC_SIZE)
#else
#define TZ_CODE_NSC_BYTES             (TZ_GUI_CODE_NSC_BYTES)
#endif

#ifdef BSP_TZ_CFG_FLASH_S_SIZE
#define TZ_CODE_S_TOTAL               (BSP_TZ_CFG_FLASH_S_SIZE)
#else
#define TZ_CODE_S_TOTAL               (TZ_GUI_CODE_S_ALLOC_BYTES)
#endif

#if defined(BSP_TZ_REG_CFSAMONA)
#define TZ_EXP_CFS                    (BSP_TZ_REG_CFSAMONA & TZ_REG_CFS_MASK)
#else
#define TZ_EXP_CFS                    (TZ_CODE_S_TOTAL & TZ_REG_CFS_MASK)
#endif

#ifdef BSP_TZ_REG_DFSAMON
#define TZ_EXP_DFS                    (BSP_TZ_REG_DFSAMON & TZ_REG_DFS_MASK)
#else
#define TZ_EXP_DFS                    (TZ_GUI_DFLASH_S_BYTES & TZ_REG_DFS_MASK)
#endif

/* SRAM: Secure+NSC end, as an offset from the SRAM region base. */
#ifdef BSP_TZ_CFG_SRAM_BOUNDARY
#define TZ_SRAM_S_TOTAL_OFFSET        ((BSP_TZ_CFG_SRAM_BOUNDARY & ~TZ_NS_OFFSET) - TZ_SRAM_S_BASE)
#else
#define TZ_SRAM_S_TOTAL_OFFSET        ((TZ_SRAM_START - TZ_SRAM_S_BASE) + TZ_GUI_SRAM_S_ALLOC_BYTES)
#endif

#if TZ_FAMILY_RA8
/* RA8 SRAM boundary registers, written at boot (Secure + optional NSC end).
 * SRAMSABAR0 only covers SRAM0 (0..384 KB): beyond that = all of SRAM0. */
#define TZ_SRAM_IDAU_END              (TZ_SRAM_S_TOTAL_OFFSET)
#define TZ_EXP_SRAM0                  (((TZ_SRAM_IDAU_END < TZ_SRAM0_SIZE) ? \
                                        TZ_SRAM_IDAU_END : TZ_SRAM0_SIZE) & TZ_REG_SRAM_MASK)
#define TZ_EXP_SRAM1                  (((TZ_SRAM_IDAU_END > TZ_SRAM0_SIZE) ? \
                                        TZ_SRAM_IDAU_END : TZ_SRAM0_SIZE) & TZ_REG_SRAM_MASK)
#ifdef BSP_TZ_REG_STBRAMSABAR
#define TZ_EXP_STBY                   (BSP_TZ_REG_STBRAMSABAR & TZ_REG_STBY_MASK)
#else
#define TZ_EXP_STBY                   (TZ_GUI_STBY_S_BYTES & TZ_REG_STBY_MASK)
#endif
#elif defined(BSP_TZ_REG_SRAMSABAR0)
#define TZ_EXP_SRAM0                  (BSP_TZ_REG_SRAMSABAR0 & TZ_REG_SRAM_MASK)   /* SSAMONA */
#else
#define TZ_EXP_SRAM0                  (TZ_SRAM_S_TOTAL_OFFSET & TZ_REG_SRAM_MASK)  /* SSAMONA */
#endif

/* Where test_ns starts: its vector table sits at the first Non-secure byte. */
#ifdef BSP_TZ_CFG_FLASH_NS_START
#define TZ_FLASH_NS_START             (BSP_TZ_CFG_FLASH_NS_START & ~TZ_NS_OFFSET)
#else
#define TZ_FLASH_NS_START             (TZ_CODE_S_BASE + TZ_CODE_S_TOTAL)
#endif
#define NS_VECTOR_ALIAS               (TZ_FLASH_NS_START | TZ_NS_OFFSET)

#endif    /* TZ_FAMILY_H */
