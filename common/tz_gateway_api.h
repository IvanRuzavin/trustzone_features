/* ===========================================================================
 * tz_gateway_api.h - the contract between the two worlds
 *
 * The Secure program (test_s) implements these functions and marks them
 * __attribute__((cmse_nonsecure_entry)). The linker then places a small
 * "gateway veneer" for each of them in the NSC (Non-secure callable) window.
 * The Non-secure program (test_ns) calls them like normal C functions; the
 * call goes through the veneer, which is the ONLY legal way into Secure code.
 *
 * Both programs include this header, so the constants below always agree.
 * ======================================================================== */
#ifndef TZ_GATEWAY_API_H
#define TZ_GATEWAY_API_H

#include <stdint.h>

/* How test_ns must attack a region (answer of tz_access_prepare()). */
#define TZ_ACCESS_MODE_NA          0U  /* nothing Secure in this region: skip      */
#define TZ_ACCESS_MODE_ARCH_BLOCK  1U  /* NS cannot even form the address: skip    */
#define TZ_ACCESS_MODE_LIVE_READ   2U  /* try to READ the Secure secret            */
#define TZ_ACCESS_MODE_LIVE_RW     3U  /* READ, WRITE, READ again (RAM regions)     */

/* Value test_ns tries to write over a Secure secret. */
#define TZ_ATTACK_PATTERN          0xA5A55A5AUL

/* Fault bits reported back to the Secure side (fault_mask). */
#define TZ_FAULT_BUS               0x00000100UL
#define TZ_FAULT_MEM               0x00000200UL
#define TZ_FAULT_HARD              0x00000400UL
#define TZ_FAULT_SECURE            0x00000800UL

/* --- Gateways, in the order test_ns calls them --------------------------- */

/* 1. "I am alive": first NS -> S call. Proves the NSC window works. */
void tz_ns_started(void);

/* 2. Show every memory region and check it against the chip. */
void tz_run_memory_tests(void);

/* 3. Attacks: begin, then for each region prepare -> attack -> report. */
void tz_access_tests_begin(void);
uint32_t tz_access_region_count(void);
uint32_t tz_access_prepare(uint32_t region);       /* returns TZ_ACCESS_MODE_* */
uint32_t tz_access_probe_address(void);            /* address to attack        */
uint32_t tz_access_register_recovery(uint32_t read_fault_site, uint32_t read_resume,
                                     uint32_t write_fault_site, uint32_t write_resume);
void tz_access_report(uint32_t region, uint32_t read_before,
                      uint32_t read_after, uint32_t fault_mask);
void tz_access_tests_end(void);

/* Something unexpected happened in the Non-secure world. Never returns. */
void tz_ns_fault(uint32_t status, uint32_t address);

#endif    /* TZ_GATEWAY_API_H */
