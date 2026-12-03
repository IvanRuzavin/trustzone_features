# =============================================================================
# tz_secure_image.cmake - test_s, the SECURE program
#
#   compiled with -mcmse      -> may define cmse_nonsecure_entry gateways
#   linked with --cmse-implib -> writes secure.o, the "import library" that
#                                tells test_ns where the gateway veneers are
# =============================================================================

set(TZ_SECURE_IMPORT_LIB "${CMAKE_BINARY_DIR}/secure.o")

add_executable(test_s
    test_s/src/main.c
    test_s/src/tz_regions.c
    test_s/src/tz_secure_init.c
    test_s/src/tz_preflight.c
    test_s/src/tz_gateways.c
    test_s/src/tz_map_tests.c
    test_s/src/tz_access_tests.c
    test_s/src/tz_faults.c
    test_s/src/tz_help.c
    test_s/src/tz_status.c
    test_s/src/ui/display.c
    test_s/src/ui/board_io.c
    test_s/src/ui/text_fmt.c
    test_s/src/ui/intro_screens.c)

target_compile_definitions(test_s PRIVATE
    _RENESAS_RA_ _RA_TZ_SECURE _RA_CORE=${TZ_RA_CORE} _RA_ORDINAL=1
    ${TZ_DEMO_OPTION_DEFINES})
target_compile_options(test_s PRIVATE ${TZ_COMMON_FLAGS} -mcmse)
target_include_directories(test_s PRIVATE
    "${TZ_GENERATED_DIR}"
    "${CMAKE_SOURCE_DIR}/common"
    "${CMAKE_SOURCE_DIR}/test_s/src")

# The Secure program uses the full mikroSDK (clocks, GPIO, SPI for the display).
target_link_libraries(test_s PRIVATE
    MikroC.Core
    MikroSDK.Board
    MikroSDK.Driver.GPIO.In
    MikroSDK.Driver.GPIO.Out
    Click.IPSDisplay2)

add_trustzone_ld_target(test_s "${TZ_LINKER}" "${TZ_SECURE_MAP_DIR}")
target_link_options(test_s PRIVATE
    -mcmse
    -Wl,--gc-sections
    -Wl,-Map,${CMAKE_BINARY_DIR}/test_s.map
    -Wl,--cmse-implib
    -Wl,--out-implib=${TZ_SECURE_IMPORT_LIB})

# Tell Ninja that linking test_s produces secure.o (test_ns needs it).
add_custom_command(TARGET test_s POST_BUILD
    BYPRODUCTS "${TZ_SECURE_IMPORT_LIB}"
    COMMAND ${CMAKE_COMMAND} -E echo "CMSE import library: ${TZ_SECURE_IMPORT_LIB}"
    VERBATIM)
