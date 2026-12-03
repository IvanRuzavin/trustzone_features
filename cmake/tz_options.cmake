# =============================================================================
# tz_options.cmake - the knobs you can turn (NECTO: Project > CMake settings)
# =============================================================================

# ON  = every screen advances after 5 s (10 s for text-heavy ones).
# OFF = wait for the board's user button. Ignored on boards without a button
#       or without the display.
option(TZ_DEMO_AUTO_ADVANCE "Advance demo screens automatically" ON)

# ON  = start with "What is TrustZone?", "How this demo works" and the
#       partition overview. OFF = go straight to the tests.
option(TZ_DEMO_EXPLAIN "Show the TrustZone explainer screens" ON)

# ON  = ignore the IPS Display 2 Click even if the board has mikroBUS
#       (LED blink codes + RAM log only).
option(TZ_DEMO_NO_DISPLAY "Run headless" OFF)

# Leave empty to pick from board.h automatically
# (button: BUTTON1/BUTTON_1/BUTTON2, LED: LED1/LED_1/LED2).
set(TZ_DEMO_NEXT_PIN     "" CACHE STRING "board.h macro of the 'next screen' button")
set(TZ_DEMO_WAIT_LED_PIN "" CACHE STRING "board.h macro of the status LED")

# 0/1 values for the generated C header (see tz_partition.cmake).
foreach(_opt TZ_DEMO_AUTO_ADVANCE TZ_DEMO_EXPLAIN)
    if(${_opt})
        set(${_opt}_VALUE 1)
    else()
        set(${_opt}_VALUE 0)
    endif()
endforeach()

# Compile definitions for the Secure program, applied in tz_secure_image.cmake.
set(TZ_DEMO_OPTION_DEFINES "")
if(NOT "${TZ_DEMO_NEXT_PIN}" STREQUAL "")
    list(APPEND TZ_DEMO_OPTION_DEFINES TZ_DEMO_NEXT_PIN=${TZ_DEMO_NEXT_PIN})
endif()
if(NOT "${TZ_DEMO_WAIT_LED_PIN}" STREQUAL "")
    list(APPEND TZ_DEMO_OPTION_DEFINES TZ_DEMO_WAIT_LED_PIN=${TZ_DEMO_WAIT_LED_PIN})
endif()
if(TZ_DEMO_NO_DISPLAY)
    list(APPEND TZ_DEMO_OPTION_DEFINES TZ_DEMO_NO_DISPLAY)
endif()
