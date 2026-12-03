# =============================================================================
# tz_nonsecure_image.cmake - test_ns, the NON-SECURE program
#
#   - links secure.o from test_s, so calls to tz_* land on the gateways
#   - brings its own tiny start-up (ns_startup.c) and does NOT link the
#     mikroSDK core: the core's SystemInit sets up clocks, which belong to
#     the Secure world and would hang the Non-secure program
# =============================================================================

add_executable(test_ns
    test_ns/src/main.c
    test_ns/src/ns_probe.c
    test_ns/src/ns_startup.c)

target_compile_definitions(test_ns PRIVATE
    _RENESAS_RA_ _RA_TZ_NONSECURE _RA_CORE=${TZ_RA_CORE} _RA_ORDINAL=2)
target_compile_options(test_ns PRIVATE ${TZ_COMMON_FLAGS})

# Headers only from the core (mcu.h / CMSIS); no core code is linked.
target_include_directories(test_ns PRIVATE
    "${CMAKE_SOURCE_DIR}/common"
    $<TARGET_PROPERTY:MikroC.Core,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(test_ns PRIVATE
    $<TARGET_PROPERTY:MikroC.Core,INTERFACE_COMPILE_DEFINITIONS>)

target_link_libraries(test_ns PRIVATE "${TZ_SECURE_IMPORT_LIB}")
add_trustzone_ld_target(test_ns "${TZ_LINKER}" "${TZ_NONSECURE_MAP_DIR}")
target_link_options(test_ns PRIVATE
    -Wl,--gc-sections
    -Wl,-Map,${CMAKE_BINARY_DIR}/test_ns.map)

# test_s must be linked first (it produces secure.o).
add_dependencies(test_ns test_s)
