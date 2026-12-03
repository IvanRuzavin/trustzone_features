/* ===========================================================================
 * board_io.c - status LEDs, the "next screen" button and screen timing
 * ======================================================================== */
#include "board_io.h"
#include "display.h"
#include "delays.h"
#include "drv/drv_digital_in.h"
#include "drv/drv_digital_out.h"
#include "tz_demo_config.h"

/* --- Pin selection from board.h ------------------------------------------ */
#if defined(TZ_DEMO_NEXT_PIN)
#define BTN_PIN    TZ_DEMO_NEXT_PIN
#elif defined(BUTTON1)
#define BTN_PIN    BUTTON1
#elif defined(BUTTON_1)
#define BTN_PIN    BUTTON_1
#elif defined(BUTTON2)
#define BTN_PIN    BUTTON2
#endif

#if defined(TZ_DEMO_WAIT_LED_PIN)
#define LED_A_PIN  TZ_DEMO_WAIT_LED_PIN
#elif defined(LED1)
#define LED_A_PIN  LED1
#elif defined(LED_1)
#define LED_A_PIN  LED_1
#elif defined(LED2)
#define LED_A_PIN  LED2
#endif

#if defined(LED1) && defined(LED2)
#define LED_B_PIN  LED2
#elif defined(LED_1) && defined(LED_2)
#define LED_B_PIN  LED_2
#elif defined(LED2) && defined(LED3)
#define LED_B_PIN  LED3
#endif

/* No button or no screen to read: always advance automatically. */
#if !defined(BTN_PIN) || !TZ_HAS_DISPLAY
#undef  TZ_DEMO_AUTO_ADVANCE
#define TZ_DEMO_AUTO_ADVANCE 1
#endif

/* Display boards: 5 s per screen. Headless: just a short heartbeat. */
#if TZ_HAS_DISPLAY
#define HOLD_MS  5000U
#else
#define HOLD_MS  250U
#endif

#if defined(LED_A_PIN)
static digital_out_t led_a;
static uint8_t led_a_ready;
#endif
#if defined(LED_B_PIN)
static digital_out_t led_b;
static uint8_t led_b_ready;
#endif
#if !TZ_DEMO_AUTO_ADVANCE
static digital_in_t button;
static uint8_t button_ready;
static uint8_t button_idle_level;
#endif

void board_io_init(void)
{
#if defined(LED_A_PIN)
    led_a_ready = (DIGITAL_OUT_SUCCESS == digital_out_init(&led_a, LED_A_PIN)) ? 1U : 0U;
    led_status_set(0U);
#endif
#if defined(LED_B_PIN)
    led_b_ready = (DIGITAL_OUT_SUCCESS == digital_out_init(&led_b, LED_B_PIN)) ? 1U : 0U;
    led_error_set(0U);
#endif
#if !TZ_DEMO_AUTO_ADVANCE
    if (DIGITAL_IN_SUCCESS == digital_in_init(&button, BTN_PIN))
    {
        Delay_ms(30U);
        button_idle_level = digital_in_read(&button);   /* works for active-high and -low */
        button_ready = 1U;
    }
#endif
}

void led_status_set(uint32_t on)
{
#if defined(LED_A_PIN)
    if (led_a_ready) { if (on) (void) digital_out_high(&led_a); else (void) digital_out_low(&led_a); }
#else
    (void) on;
#endif
}

static void led_status_toggle(void)
{
#if defined(LED_A_PIN)
    if (led_a_ready) (void) digital_out_toggle(&led_a);
#endif
}

void led_error_set(uint32_t on)
{
#if defined(LED_B_PIN)
    if (led_b_ready) { if (on) (void) digital_out_high(&led_b); else (void) digital_out_low(&led_b); return; }
#endif
    led_status_set(on);
}

/* Takes about (blinks * 500 + 1500) ms. */
void led_blink_code(uint32_t blinks)
{
    for (uint32_t i = 0U; i < blinks; ++i)
    {
        led_error_set(1U);
        Delay_ms(200U);
        led_error_set(0U);
        Delay_ms(300U);
    }
    Delay_ms(1500U);
}

void screen_footer(uint16_t y)
{
#if TZ_DEMO_AUTO_ADVANCE
    ui_text(y, "AUTO NEXT: 5 SEC", UI_TEXT);
#else
    ui_text(y, "PRESS BUTTON FOR NEXT", UI_TEXT);
#endif
}

void screen_wait(void)
{
    led_status_toggle();               /* heartbeat, visible on headless boards */
#if TZ_DEMO_AUTO_ADVANCE
    Delay_ms(HOLD_MS);
#else
    if (!button_ready)
    {
        Delay_ms(HOLD_MS);
        return;
    }
    /* Wait for press (blink while waiting), then for release. */
    uint32_t ms = 0U;
    while (digital_in_read(&button) == button_idle_level)
    {
        Delay_ms(20U);
        if ((ms += 20U) >= 250U) { led_status_toggle(); ms = 0U; }
    }
    Delay_ms(35U);
    while (digital_in_read(&button) != button_idle_level) Delay_ms(10U);
    Delay_ms(35U);
#endif
}

void screen_wait_long(void)
{
#if TZ_DEMO_AUTO_ADVANCE
    led_status_toggle();
    Delay_ms(2U * HOLD_MS);
#else
    screen_wait();
#endif
}
