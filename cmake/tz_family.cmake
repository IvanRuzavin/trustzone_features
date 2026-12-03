# =============================================================================
# tz_family.cmake - which RA family is this, and is its core TrustZone-ready?
#
#   RA4 / RA6 : Cortex-M33   (CORE_NAME from NECTO, e.g. "M33EF")
#   RA8       : Cortex-M85   (CORE_NAME "M85")
#
# Sets:  TZ_CPU_FLAGS  TZ_RA_CORE  TZ_LINKER  TZ_SECURE_MAP_DIR  TZ_NONSECURE_MAP_DIR
# =============================================================================

if("${CORE_NAME}" MATCHES "M85")
    set(TZ_FAMILY "RA8")
    set(TZ_FAMILY_RA8_VALUE 1)
    set(TZ_CPU_FLAGS -mcpu=cortex-m85+nopacbti -mfloat-abi=hard)
    set(TZ_RA_CORE CM85)
else()
    set(TZ_FAMILY "RA4/RA6")
    set(TZ_FAMILY_RA8_VALUE 0)
    set(TZ_CPU_FLAGS -mcpu=cortex-m33 -mfpu=fpv5-sp-d16 -mfloat-abi=hard)
    set(TZ_RA_CORE CM33)
endif()
# Where does the IDAU boundary live?
#   option settings (DLM parts): programmed once with rfp-cli
#   registers       (no DLM: RA4E2, RA4T1, RA6E2, RA6T3): written by test_s at
#                   every boot, exactly like FSP's R_BSP_SecurityInit()
# The MCU def can say so explicitly with trustzone.partition_method = "runtime".
set(TZ_IDAU_AT_BOOT_VALUE 0)
if("${MCU_NAME}" MATCHES "^R7FA(4E2|4T1|6E2|6T3)")
    set(TZ_IDAU_AT_BOOT_VALUE 1)
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/.meproject/setup/setup.json")
    file(READ "${CMAKE_SOURCE_DIR}/.meproject/setup/setup.json" _setup)
    string(JSON _method ERROR_VARIABLE _err GET "${_setup}" target mcu trustzone partition_method)
    if(NOT _err AND "${_method}" STREQUAL "runtime")
        set(TZ_IDAU_AT_BOOT_VALUE 1)
    endif()
endif()
if(TZ_IDAU_AT_BOOT_VALUE)
    message(STATUS "TrustZone demo: ${MCU_NAME} -> family ${TZ_FAMILY}, boundary written at boot (no DLM)")
else()
    message(STATUS "TrustZone demo: ${MCU_NAME} -> family ${TZ_FAMILY}")
endif()

# Flags shared by both programs.
set(TZ_COMMON_FLAGS
    -mthumb ${TZ_CPU_FLAGS}
    -ffunction-sections -fdata-sections -Wall -Wextra -g)

# One device linker script, linked twice. Each program gets its own
# memory_map.ld (written by NECTO from the TrustZone partition):
#   FileLinker/secure/memory_map.ld      -> test_s
#   FileLinker/nonsecure/memory_map.ld   -> test_ns
string(TOLOWER "${MCU_NAME}" _mcu_lower)
set(TZ_SETUP_DIR          "${CMAKE_SOURCE_DIR}/.meproject/setup")
set(TZ_LINKER             "${TZ_SETUP_DIR}/FileLinker/${_mcu_lower}.ld")
set(TZ_SECURE_MAP_DIR     "${TZ_SETUP_DIR}/FileLinker/secure")
set(TZ_NONSECURE_MAP_DIR  "${TZ_SETUP_DIR}/FileLinker/nonsecure")

# Stop early, with a clear message, if the installed core cannot do TrustZone
# for this MCU (instead of an obscure linker error later).
if(EXISTS "${TZ_LINKER}")
    file(READ "${TZ_LINKER}" _ld)
    if(_ld MATCHES "\\.gnu\\.sgstubs[ \t]+ALIGN\\(\\.,")
        message(FATAL_ERROR
            "Old TrustZone linker script for ${MCU_NAME}. Install the updated RA "
            "core and re-apply the NECTO setup (.meproject/setup is regenerated).")
    endif()
    if(NOT _ld MATCHES "INCLUDE memory_map.ld")
        message(FATAL_ERROR
            "The ${MCU_NAME} linker script has no 'INCLUDE memory_map.ld': the "
            "installed core has no TrustZone linker support for this MCU yet "
            "(e.g. the R7KA8 parts: RA8P1, RA8D2, RA8M2, RA8T2).")
    endif()
endif()
