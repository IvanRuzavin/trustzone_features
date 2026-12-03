/* ===========================================================================
 * tz_faults.c - Secure fault handlers and the "TRUSTZONE VIOLATION" screen
 * ======================================================================== */
#include "mcu.h"
#include "tz_faults.h"
#include "tz_access_tests.h"
#include "tz_help.h"
#include "tz_status.h"
#include "tz_gateway_api.h"

#define SAU_SFSR  (*(volatile uint32_t *) 0xE000EDE4UL)
#define SAU_SFAR  (*(volatile uint32_t *) 0xE000EDE8UL)

#define SFSR_INVEP   0x01U   /* NS jumped into Secure code that is not a gateway */
#define EXC_RETURN_FROM_SECURE 0x40U

static uint32_t ns_frame_captured;   /* 1 = the fault came from test_ns */
#define SFSR_AUVIOL  0x08U   /* NS touched Secure memory                         */

/* Plain-language hints, picked by the fault name. */
static void add_fault_hints(help_page_t *p, const char *name, uint32_t status)
{
    if ((name[0] == 'B') && (name[1] == 'A'))                     /* BAD NS VECTOR */
    {
        help_add(p, UI_TEXT, "THE NS IMAGE IS MISSING");
        help_add(p, UI_TEXT, "OR LINKED TO ANOTHER");
        help_add(p, UI_TEXT, "ADDRESS.");
        help_add(p, UI_WARN, "FIX:");
        help_add(p, UI_TEXT, "1 FLASH test_ns TOO");
        help_add(p, UI_TEXT, "  (ACTIVE TARGET test_ns)");
        help_add(p, UI_TEXT, "2 AFTER ANY PARTITION");
        help_add(p, UI_TEXT, "  CHANGE REBUILD BOTH");
        help_add(p, UI_TEXT, "  test_s AND test_ns");
    }
    else if (name[0] == 'S')                                      /* SECUREFAULT */
    {
        if (status & SFSR_INVEP)
        {
            help_add(p, UI_WARN, "INVEP: NS CALLED A NON-");
            help_add(p, UI_WARN, "GATEWAY SECURE ADDRESS");
            help_add(p, UI_TEXT, "CHECK CODE FLASH NSC");
            help_add(p, UI_TEXT, "SIZE AND REBUILD test_s");
            help_add(p, UI_TEXT, "FIRST, THEN test_ns.");
        }
        else if (status & SFSR_AUVIOL)
        {
            help_add(p, UI_WARN, "AUVIOL: NS TOUCHED");
            help_add(p, UI_WARN, "SECURE MEMORY");
            help_add(p, UI_TEXT, "NS IMAGE LINKED INTO A");
            help_add(p, UI_TEXT, "SECURE AREA: PARTITION");
            help_add(p, UI_TEXT, "ON BOARD != BUILD.");
            help_add(p, UI_TEXT, "REBUILD + FLASH BOTH,");
            help_add(p, UI_TEXT, "POWER-CYCLE.");
        }
        else
        {
            help_add(p, UI_TEXT, "SECURITY STATE ERROR.");
            help_add(p, UI_TEXT, "SFSR BITS: 1=INVEP");
            help_add(p, UI_TEXT, " 2=INVIS 4=INVER");
            help_add(p, UI_TEXT, " 8=AUVIOL 10=INVTRAN");
            help_add(p, UI_TEXT, "REBUILD + FLASH BOTH.");
        }
    }
    else if ((name[0] == 'N') && (name[1] == 'S') && (name[3] == 'R'))  /* NS RETURNED */
    {
        help_add(p, UI_TEXT, "THE NS main() RETURNED.");
        help_add(p, UI_TEXT, "test_ns MUST NEVER EXIT.");
    }
    else
    {
        help_add(p, UI_TEXT, "UNEXPECTED FAULT OUTSIDE");
        help_add(p, UI_TEXT, "A DEMO ACCESS PROBE.");
        help_add(p, UI_WARN, "USUAL CAUSES:");
        help_add(p, UI_TEXT, "- test_s/test_ns BUILT");
        help_add(p, UI_TEXT, "  FOR OTHER PARTITION");
        help_add(p, UI_TEXT, "- BOUNDARY NOT FLASHED");
        help_add(p, UI_TEXT, "- NS USES A SECURE");
        help_add(p, UI_TEXT, "  PERIPHERAL / PIN");
        help_add(p, UI_TEXT, "FIX: REBUILD + FLASH BOTH");
        help_add(p, UI_TEXT, "IMAGES, POWER-CYCLE.");
    }
}

void tz_fatal(const char *name, uint32_t status, uint32_t address)
{
    help_page_t *p;
    __disable_irq();

    tz_demo_status.fault_status = status;
    tz_demo_status.fault_address = address;
    help_reset();
    p = help_page("TRUSTZONE VIOLATION", UI_BAD);
    help_add(p, UI_WARN, "ACCESS BLOCKED");
    help_add(p, UI_TEXT, name);
    help_add_hex(p, UI_TEXT, "STATUS  ", status);
    help_add_hex(p, UI_TEXT, "ADDRESS ", address);
    if (ns_frame_captured)
    {
        /* PC 0x00000000 = test_ns jumped to address 0 (e.g. a wiped return
         * address or a NULL function pointer). */
        help_add(p, UI_DIM, "IN test_ns AT:");
        help_add_hex(p, UI_TEXT, "NS PC   ", tz_demo_status.fault_ns_pc);
        help_add_hex(p, UI_TEXT, "NS LR   ", tz_demo_status.fault_ns_lr);
    }

    p = help_page("WHAT TO DO", UI_BG);
    add_fault_hints(p, name, status);
    help_show_forever(TZ_ERR_FAULT);
}

/* Remember where test_ns was when it faulted (its stacked PC and LR). */
static void capture_ns_frame(uint32_t exc_return)
{
    const uint32_t *frame;
    if (0U != (exc_return & EXC_RETURN_FROM_SECURE)) return;     /* fault came from Secure */
    frame = (const uint32_t *) (uintptr_t) ((0U != (__TZ_get_CONTROL_NS() & CONTROL_SPSEL_Msk))
                                             ? __TZ_get_PSP_NS() : __TZ_get_MSP_NS());
    if (frame == 0) return;
    tz_demo_status.fault_ns_lr = frame[5];
    tz_demo_status.fault_ns_pc = frame[6];
    ns_frame_captured = 1U;
}

/* ---------------------------------------------------------------------------
 * Handlers. Each first asks the attack module "was this one of yours?".
 * r0 = EXC_RETURN tells which stack (and security state) faulted.
 * ------------------------------------------------------------------------ */
__attribute__((used, noinline)) static void secure_fault_c(uint32_t exc_return)
{
    const uint32_t sfsr = SAU_SFSR;
    const uint32_t sfar = SAU_SFAR;

    if ((0U != (sfsr & SFSR_AUVIOL)) && tz_access_recover(exc_return, TZ_FAULT_SECURE))
    {
        SAU_SFSR = sfsr;             /* write-one-to-clear */
        __DSB();
        __ISB();
        return;
    }
    capture_ns_frame(exc_return);
    tz_fatal("SECUREFAULT", sfsr, sfar);
}

__attribute__((used, noinline)) static void secure_bus_fault_c(uint32_t exc_return)
{
    const uint32_t cfsr = SCB->CFSR;
    const uint32_t bfar = SCB->BFAR;

    if (tz_access_recover(exc_return, TZ_FAULT_BUS))
    {
        SCB->CFSR = cfsr;
        __DSB();
        __ISB();
        return;
    }
    capture_ns_frame(exc_return);
    tz_fatal(tz_access_recovery_armed() ? "PROBE RECOVERY FAIL" : "BUSFAULT", cfsr, bfar);
}

__attribute__((used, noinline)) static void secure_hard_fault_c(uint32_t exc_return)
{
    const uint32_t hfsr = SCB->HFSR;

    if (tz_access_recover(exc_return, TZ_FAULT_HARD))
    {
        const uint32_t cfsr = SCB->CFSR;
        if (cfsr != 0U) SCB->CFSR = cfsr;
        SCB->HFSR = hfsr;
        __DSB();
        __ISB();
        return;
    }
    capture_ns_frame(exc_return);
    tz_fatal("HARDFAULT", hfsr, SCB->BFAR);
}

__attribute__((naked)) void SecureFault_Handler(void)
{
    __asm volatile("mov r0, lr\n"
                   "b secure_fault_c\n");
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile("mov r0, lr\n"
                   "b secure_bus_fault_c\n");
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile("mov r0, lr\n"
                   "b secure_hard_fault_c\n");
}
