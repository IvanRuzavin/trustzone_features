/* ===========================================================================
 * ns_probe.h - one attack on one Secure address, survived safely
 *
 * The attack is a single load (and store) instruction. If TrustZone blocks
 * it with a fault, the fault handler skips that instruction, makes the read
 * return 0 and records which fault happened. Execution simply continues.
 * ======================================================================== */
#ifndef NS_PROBE_H
#define NS_PROBE_H

#include <stdint.h>

typedef struct
{
    uint32_t read_before;   /* value read before the write attempt */
    uint32_t read_after;    /* value read after the write attempt  */
    uint32_t fault_mask;    /* TZ_FAULT_* + bit per faulted phase  */
} ns_probe_result_t;

void ns_probe_init(void);   /* enable BusFault/MemManage reporting */

/* Ask the Secure side to recover our probe instructions too (SecureFault
 * is handled in the Secure world). Returns 0 if it refused. */
uint32_t ns_probe_register_with_secure(void);

/* Read (and if `write` is set: write, read again) at `address`. */
ns_probe_result_t ns_probe_attack(uint32_t address, uint32_t write);

#endif    /* NS_PROBE_H */
