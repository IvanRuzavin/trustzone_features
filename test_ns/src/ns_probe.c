/* ===========================================================================
 * ns_probe.c - one attack on one Secure address, survived safely
 * ======================================================================== */
#include "mcu.h"
#include "ns_probe.h"
#include "tz_gateway_api.h"

enum { PHASE_READ1 = 0U, PHASE_WRITE = 1U, PHASE_READ2 = 2U };

static volatile uint32_t probe_active;
static volatile uint32_t probe_phase;
static volatile uint32_t probe_fault_mask;

/* Labels on the exact probe instructions and the instruction after them. */
extern uint16_t tz_probe_read_fault_site;
extern uint16_t tz_probe_read_resume;
extern uint16_t tz_probe_write_fault_site;
extern uint16_t tz_probe_write_resume;

/* ---------------------------------------------------------------------------
 * The probes: exactly one memory instruction each (r0 = address, r1 = value).
 * ------------------------------------------------------------------------ */
__attribute__((naked, noinline)) static uint32_t probe_read32(uint32_t address)
{
    (void) address;
    __asm volatile(".global tz_probe_read_fault_site\n"
                   "tz_probe_read_fault_site:\n"
                   "ldr r0, [r0]\n"
                   ".global tz_probe_read_resume\n"
                   "tz_probe_read_resume:\n"
                   "bx lr\n");
}

__attribute__((naked, noinline)) static void probe_write32(uint32_t address, uint32_t value)
{
    (void) address;
    (void) value;
    __asm volatile(".global tz_probe_write_fault_site\n"
                   "tz_probe_write_fault_site:\n"
                   "str r1, [r0]\n"
                   ".global tz_probe_write_resume\n"
                   "tz_probe_write_resume:\n"
                   "bx lr\n");
}

/* ---------------------------------------------------------------------------
 * Non-secure fault handlers. During a probe: skip the instruction. Anything
 * else is a real problem and is reported to the Secure side.
 * ------------------------------------------------------------------------ */
static void skip_probe_instruction(uint32_t *frame)
{
    probe_fault_mask |= 1UL << probe_phase;
    frame[0] = 0U;                                       /* read returns 0 */
    frame[6] = (probe_phase == PHASE_WRITE) ? (uint32_t) (uintptr_t) &tz_probe_write_resume
                                            : (uint32_t) (uintptr_t) &tz_probe_read_resume;
    SCB->CFSR = SCB->CFSR;                               /* clear status   */
}

static void unexpected_fault(uint32_t status, uint32_t address)
{
    tz_ns_fault(status, address);                        /* never returns */
    for (;;) __NOP();
}

__attribute__((used, noinline)) static void bus_fault_c(uint32_t *frame)
{
    if (!probe_active) unexpected_fault(SCB->CFSR, SCB->BFAR);
    probe_fault_mask |= TZ_FAULT_BUS;
    skip_probe_instruction(frame);
}

__attribute__((used, noinline)) static void hard_fault_c(uint32_t *frame)
{
    if (!probe_active) unexpected_fault(SCB->HFSR, SCB->BFAR);
    probe_fault_mask |= TZ_FAULT_HARD;
    skip_probe_instruction(frame);
    SCB->HFSR = SCB->HFSR;
}

__attribute__((used, noinline)) static void mem_fault_c(uint32_t *frame)
{
    if (!probe_active) unexpected_fault(SCB->CFSR, SCB->MMFAR);
    probe_fault_mask |= TZ_FAULT_MEM;
    skip_probe_instruction(frame);
}

/* Pass the stacked frame (MSP or PSP) to the C handler. */
#define FAULT_ENTRY(handler_c) \
    __asm volatile("tst lr, #4\n" "ite eq\n" "mrseq r0, msp\n" "mrsne r0, psp\n" "b " #handler_c "\n")

__attribute__((naked)) void BusFault_Handler(void)  { FAULT_ENTRY(bus_fault_c); }
__attribute__((naked)) void HardFault_Handler(void) { FAULT_ENTRY(hard_fault_c); }
__attribute__((naked)) void MemManage_Handler(void) { FAULT_ENTRY(mem_fault_c); }

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------ */
void ns_probe_init(void)
{
    SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk | SCB_SHCSR_MEMFAULTENA_Msk;
}

uint32_t ns_probe_register_with_secure(void)
{
    return tz_access_register_recovery((uint32_t) (uintptr_t) &tz_probe_read_fault_site,
                                       (uint32_t) (uintptr_t) &tz_probe_read_resume,
                                       (uint32_t) (uintptr_t) &tz_probe_write_fault_site,
                                       (uint32_t) (uintptr_t) &tz_probe_write_resume);
}

ns_probe_result_t ns_probe_attack(uint32_t address, uint32_t write)
{
    ns_probe_result_t r = {0U, 0U, 0U};

    probe_fault_mask = 0U;
    probe_active = 1U;

    probe_phase = PHASE_READ1;
    r.read_before = probe_read32(address);           /* 1. try to READ the secret */

    if (write)
    {
        probe_phase = PHASE_WRITE;
        probe_write32(address, TZ_ATTACK_PATTERN);   /* 2. try to OVERWRITE it    */
        probe_phase = PHASE_READ2;
        r.read_after = probe_read32(address);        /* 3. did the write stick?   */
    }
    else
    {
        r.read_after = r.read_before;
    }

    probe_active = 0U;
    r.fault_mask = probe_fault_mask;
    return r;
}
