# =============================================================================
# Renesas RA TrustZone demo - one project, two programs:
#
#   test_s   SECURE program      boots first, owns display/LEDs, runs checks
#   test_ns  NON-SECURE program  the "application": calls gateways, attacks
#
# Works for every TrustZone-capable RA family (RA4, RA6, RA8). The MCU,
# board and partition come from the NECTO project setup.
# =============================================================================
cmake_minimum_required(VERSION 3.21)
project(ra_tz_demo LANGUAGES C ASM)

include(mikroeUtils)

# Tell NECTO this is a TrustZone project and which target is which.
set(PROJECT_TYPE      "trustzone" CACHE STRING "NECTO project type"    FORCE)
set(SECURE_TARGET     "test_s"    CACHE STRING "Secure executable"     FORCE)
set(NONSECURE_TARGET  "test_ns"   CACHE STRING "Non-secure executable" FORCE)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(tz_options)          # demo options (auto-advance, explainer, headless...)
include(tz_family)           # RA4/RA6 or RA8: CPU flags, linker script checks
include(tz_partition)        # NECTO partition -> generated/tz_demo_config.h

# mikroSDK pieces used by the Secure program, and the display driver.
find_package(MikroC.Core REQUIRED)
find_package(MikroSDK.Board REQUIRED)
find_package(MikroSDK.Driver.GPIO.In REQUIRED)
find_package(MikroSDK.Driver.GPIO.Out REQUIRED)
add_subdirectory(lib_ipsdisplay2)

include(tz_secure_image)     # test_s  + secure.o (gateway import library)
include(tz_nonsecure_image)  # test_ns, linked against secure.o
