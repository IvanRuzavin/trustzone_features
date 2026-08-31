cmake_minimum_required(VERSION 3.21)
project(ra6m4_trust_zone LANGUAGES C ASM)

include(mikroeUtils)

set(PROJECT_TYPE     "trustzone" CACHE STRING "NECTO project type" FORCE)
set(SECURE_TARGET    "test_s"    CACHE STRING "Secure ELF target" FORCE)
set(NONSECURE_TARGET "test_ns"   CACHE STRING "Non-secure ELF target" FORCE)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

set(ARM_COMMON_C_FLAGS
  -mthumb
  -mfloat-abi=hard
  -mcpu=cortex-m33
  -O2
  -ffunction-sections
  -fdata-sections
  -fno-strict-aliasing
  -Wall
  -Wextra
  -g
)

string(TOLOWER "${MCU_NAME}" MCU_NAME_LOWER)
set(TRUSTZONE_LINKER_FILE "${CMAKE_CURRENT_LIST_DIR}/.meproject/setup/FileLinker/${MCU_NAME_LOWER}.ld")
set(NS_MEMORY_MAP_DIR "${CMAKE_CURRENT_LIST_DIR}/.meproject/setup/FileLinker/nonsecure")
set(S_MEMORY_MAP_DIR  "${CMAKE_CURRENT_LIST_DIR}/.meproject/setup/FileLinker/secure")

add_subdirectory(lib_ipsdisplay2)
find_package(MikroC.Core REQUIRED)
find_package(MikroSDK.Board REQUIRED)

add_executable(test_s
  ${CMAKE_SOURCE_DIR}/test_s/src/main.c
  ${CMAKE_SOURCE_DIR}/test_s/src/hal_entry.c
)
target_compile_definitions(test_s PRIVATE _RENESAS_RA_ _RA_TZ_SECURE BSP_TZ_SECURE_BUILD=1 BSP_TZ_NONSECURE_BUILD=0)
target_compile_options(test_s PRIVATE ${ARM_COMMON_C_FLAGS} -mcmse)
target_link_libraries(test_s PUBLIC MikroC.Core MikroSDK.Board Click.IPSDisplay2)
add_trustzone_ld_target(test_s "${TRUSTZONE_LINKER_FILE}" "${S_MEMORY_MAP_DIR}")
set(SECURE_IMPORT_LIB ${CMAKE_BINARY_DIR}/secure.o)
target_link_options(test_s PRIVATE
  "-Wl,--gc-sections"
  "--specs=nano.specs"
  "-Wl,-Map,${CMAKE_BINARY_DIR}/test_s.map"
  "-Wl,--cmse-implib"
  "-Wl,--out-implib=${SECURE_IMPORT_LIB}"
)

add_executable(test_ns
  ${CMAKE_SOURCE_DIR}/test_ns/src/main.c
  ${CMAKE_SOURCE_DIR}/test_ns/src/hal_entry.c
)
target_compile_definitions(test_ns PRIVATE _RENESAS_RA_ _RA_TZ_NONSECURE BSP_TZ_SECURE_BUILD=0 BSP_TZ_NONSECURE_BUILD=1)
target_compile_options(test_ns PRIVATE ${ARM_COMMON_C_FLAGS})
target_link_libraries(test_ns PUBLIC MikroC.Core ${SECURE_IMPORT_LIB})
add_trustzone_ld_target(test_ns "${TRUSTZONE_LINKER_FILE}" "${NS_MEMORY_MAP_DIR}")
target_link_options(test_ns PRIVATE
  "-Wl,--gc-sections"
  "--specs=nano.specs"
  "-Wl,-Map,${CMAKE_BINARY_DIR}/test_ns.map"
)
add_dependencies(test_ns test_s)

set(TEST_NS_HEX ${CMAKE_BINARY_DIR}/test_ns.hex)
set(TEST_S_HEX  ${CMAKE_BINARY_DIR}/test_s.hex)
set(MERGED_HEX  ${CMAKE_BINARY_DIR}/merged.hex)
