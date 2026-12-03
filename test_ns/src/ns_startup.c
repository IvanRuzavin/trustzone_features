/* ===========================================================================
 * Minimal Non-secure start-up for the RA TrustZone demo.
 *
 * Why this file exists: without it, test_ns pulls Reset_Handler/__Vectors/
 * SystemInit from the mikroSDK core library (lib_core.a). On every RA core
 * except the newest RA8M1 that SystemInit reconfigures clocks, flash cache
 * and protected registers - which are Secure-owned once TrustZone is active,
 * so the Non-secure image hangs or faults during start-up.
 *
 * The Secure image (test_s) has already configured clocks, SAU/IDAU and
 * NSACR before it jumps here, so the Non-secure image only needs its C
 * runtime: copy .data, clear .bss, run constructors, enable its FPU, main().
 * This mirrors FSP's BSP_TZ_CFG_SKIP_INIT path for Non-secure projects.
 *
 * Section and symbol names follow the RA linker scripts in core_packages
 * (.fixed_vectors, __ram_from_flash$$, __ram_zero$$, __init_array_*).
 * ======================================================================== */
#include <stdint.h>
#include <string.h>
#include "mcu.h"

#define NS_MAIN_STACK_BYTES 0x1000U

/* Linker-script symbols with '$$' in their names, reached through asm labels. */
extern uint8_t ns_rff_base  __asm__("__ram_from_flash$$Base");
extern uint8_t ns_rff_load  __asm__("__ram_from_flash$$Load");
extern uint8_t ns_rff_limit __asm__("__ram_from_flash$$Limit");
extern uint8_t ns_rz_base   __asm__("__ram_zero$$Base");
extern uint8_t ns_rz_limit  __asm__("__ram_zero$$Limit");
/* Not present in every RA linker script (e.g. RA4M2): weak, may be NULL. */
extern uint8_t ns_rzn_base  __asm__("__ram_zero_nocache$$Base") __attribute__((weak));
extern uint8_t ns_rzn_limit __asm__("__ram_zero_nocache$$Limit") __attribute__((weak));

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

int main(void);
void Reset_Handler(void);
void ns_default_handler(void);

/* The stack MUST NOT live in .bss: Reset_Handler clears .bss while it runs on
 * this stack, which would wipe memset's saved return address and "return" to
 * address 0 (SecureFault INVEP on RA8). ".stack.*" goes to the linker
 * script's __ram_thread_stack$$ section (NOLOAD, never cleared). */
static uint8_t ns_main_stack[NS_MAIN_STACK_BYTES]
    __attribute__((section(".stack.ns_main"), aligned(8), used));

void Reset_Handler(void)
{
    /* Enable CP10/CP11 for the Non-secure state (NSACR was opened by test_s). */
    SCB->CPACR |= (0xFUL << 20U);
    __DSB();
    __ISB();

    memcpy(&ns_rff_base, &ns_rff_load, (size_t) (&ns_rff_limit - &ns_rff_base));
    memset(&ns_rz_base, 0, (size_t) (&ns_rz_limit - &ns_rz_base));
    if ((&ns_rzn_base != (uint8_t *) 0) && (&ns_rzn_limit != (uint8_t *) 0))
    {
        memset(&ns_rzn_base, 0, (size_t) (&ns_rzn_limit - &ns_rzn_base));
    }

    for (void (**fn)(void) = __init_array_start; fn < __init_array_end; ++fn)
    {
        (*fn)();
    }

    (void) main();
    for (;;)
    {
        __NOP();
    }
}

void ns_default_handler(void)
{
    for (;;)
    {
        __NOP();
    }
}

void NMI_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void HardFault_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void MemManage_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void BusFault_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void SVC_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void DebugMon_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void PendSV_Handler(void) __attribute__((weak, alias("ns_default_handler")));
void SysTick_Handler(void) __attribute__((weak, alias("ns_default_handler")));

typedef void (*ns_vector_t)(void);

/* The Secure image reads [0] (MSP_NS) and [1] (reset) from this table and
 * sets SCB_NS->VTOR to it. */
const ns_vector_t __Vectors[16] __attribute__((section(".fixed_vectors"), used)) =
{
    (ns_vector_t) (uintptr_t) (ns_main_stack + NS_MAIN_STACK_BYTES),
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0,                  /* SecureFault: Secure only */
    0,
    0,
    0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,
};
