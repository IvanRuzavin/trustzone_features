#include <stdint.h>
#include "mcu.h"

#define TZ_ATTACK_PATTERN       0xA5A55A5AUL
#define TZ_ACCESS_COUNT         5U
#define TZ_ACCESS_MODE_NA       0U
#define TZ_ACCESS_MODE_ARCH     1U
#define TZ_ACCESS_MODE_READ     2U
#define TZ_ACCESS_MODE_RW       3U
#define TZ_FAULT_BUS            0x00000100UL
#define TZ_FAULT_MEM            0x00000200UL
#define TZ_FAULT_HARD           0x00000400UL

extern void tz_ns_started(void);
extern void tz_run_memory_tests(void);
extern void tz_access_tests_begin(void);
extern uint32_t tz_access_prepare(uint32_t region);
extern uint32_t tz_access_probe_address(void);
extern uint32_t tz_access_register_recovery(uint32_t read_fault_site, uint32_t read_resume,
                                             uint32_t write_fault_site, uint32_t write_resume);
extern void tz_access_report(uint32_t region, uint32_t read_before,
                             uint32_t read_after, uint32_t fault_mask);
extern void tz_access_tests_end(void);
extern void tz_ns_fault(uint32_t status, uint32_t address);

static volatile uint32_t probe_active;
static volatile uint32_t probe_phase;
static volatile uint32_t probe_fault_mask;

enum
{
    PROBE_PHASE_READ1 = 0U,
    PROBE_PHASE_WRITE = 1U,
    PROBE_PHASE_READ2 = 2U
};

extern uint16_t tz_probe_read_fault_site;
extern uint16_t tz_probe_read_resume;
extern uint16_t tz_probe_write_fault_site;
extern uint16_t tz_probe_write_resume;

__attribute__((naked, noinline)) static uint32_t probe_read32(uint32_t address)
{
    __asm volatile(
        ".global tz_probe_read_fault_site\n"
        "tz_probe_read_fault_site:\n"
        "ldr r0, [r0]\n"
        ".global tz_probe_read_resume\n"
        "tz_probe_read_resume:\n"
        "bx lr\n");
}

__attribute__((naked, noinline)) static void probe_write32(uint32_t address, uint32_t value)
{
    __asm volatile(
        ".global tz_probe_write_fault_site\n"
        "tz_probe_write_fault_site:\n"
        "str r1, [r0]\n"
        ".global tz_probe_write_resume\n"
        "tz_probe_write_resume:\n"
        "bx lr\n");
}

static void probe_fault_recover(uint32_t *stack)
{
    uint32_t bit = 1UL << probe_phase;
    probe_fault_mask |= bit;

    /* r0 is the return value for probe_read32(). Return zero after a fault. */
    stack[0] = 0U;
    if (probe_phase == PROBE_PHASE_WRITE)
    {
        stack[6] = (uint32_t) (uintptr_t) &tz_probe_write_resume;
    }
    else
    {
        stack[6] = (uint32_t) (uintptr_t) &tz_probe_read_resume;
    }

    /* Clear configurable fault status bits before exception return. */
    SCB->CFSR = SCB->CFSR;
}

static void unexpected_fault(uint32_t status, uint32_t address)
{
    tz_ns_fault(status, address);
    for (;;) __NOP();
}

__attribute__((used, noinline)) static void bus_fault_c(uint32_t *stack)
{
    if (probe_active)
    {
        probe_fault_mask |= TZ_FAULT_BUS;
        probe_fault_recover(stack);
        return;
    }
    unexpected_fault(SCB->CFSR, SCB->BFAR);
}

__attribute__((used, noinline)) static void hard_fault_c(uint32_t *stack)
{
    if (probe_active)
    {
        probe_fault_mask |= TZ_FAULT_HARD;
        probe_fault_recover(stack);
        SCB->HFSR = SCB->HFSR;
        return;
    }
    unexpected_fault(SCB->HFSR, SCB->BFAR);
}

__attribute__((used, noinline)) static void mem_fault_c(uint32_t *stack)
{
    if (probe_active)
    {
        probe_fault_mask |= TZ_FAULT_MEM;
        probe_fault_recover(stack);
        return;
    }
    unexpected_fault(SCB->CFSR, SCB->MMFAR);
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "b bus_fault_c\n");
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "b hard_fault_c\n");
}

__attribute__((naked)) void MemManage_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "b mem_fault_c\n");
}

static void run_one_access_test(uint32_t region)
{
    uint32_t mode = tz_access_prepare(region);
    uint32_t address;
    uint32_t read_before = 0U;
    uint32_t read_after = 0U;

    if ((mode == TZ_ACCESS_MODE_NA) || (mode == TZ_ACCESS_MODE_ARCH))
    {
        return;
    }

    address = tz_access_probe_address();
    probe_fault_mask = 0U;

    /* A real TrustZone violation is normally delivered as SecureFault to the
     * Secure image. Register the exact one-instruction probe sites and resume
     * labels so the Secure handler can repair the interrupted NS stack frame. */
    if (0U == tz_access_register_recovery(
                 (uint32_t) (uintptr_t) &tz_probe_read_fault_site,
                 (uint32_t) (uintptr_t) &tz_probe_read_resume,
                 (uint32_t) (uintptr_t) &tz_probe_write_fault_site,
                 (uint32_t) (uintptr_t) &tz_probe_write_resume))
    {
        tz_access_report(region, 0U, 0U, TZ_FAULT_HARD);
        return;
    }

    probe_active = 1U;

    probe_phase = PROBE_PHASE_READ1;
    read_before = probe_read32(address);

    if (mode == TZ_ACCESS_MODE_RW)
    {
        probe_phase = PROBE_PHASE_WRITE;
        probe_write32(address, TZ_ATTACK_PATTERN);

        probe_phase = PROBE_PHASE_READ2;
        read_after = probe_read32(address);
    }
    else
    {
        read_after = read_before;
    }

    probe_active = 0U;
    tz_access_report(region, read_before, read_after, probe_fault_mask);
}

int main(void)
{
    SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk | SCB_SHCSR_MEMFAULTENA_Msk;

    tz_ns_started();
    tz_run_memory_tests();

    tz_access_tests_begin();
    for (uint32_t region = 0U; region < TZ_ACCESS_COUNT; ++region)
    {
        run_one_access_test(region);
    }
    tz_access_tests_end();

    for (;;) __NOP();
    return 0;
}
