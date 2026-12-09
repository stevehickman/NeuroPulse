# NeurOne Two-Layer UHDR Key Scheme — CMake Build
# Target: NXP i.MX RT1062 (Cortex-M7, 600 MHz)
# Document: NP-FW-EMMC-002 Rev 1 §C
#
# Static library linked into the main application.  Does NOT produce a
# standalone binary.
#
# Prerequisites:
#   - ARM GNU Toolchain (arm-none-eabi-gcc >= 12.3)
#   - CMake >= 3.20
#   - Parent project must provide:
#       NP_PLATFORM_INCLUDE_DIRS — FreeRTOS headers and platform HAL (TRNG,
#       Argon2id, CAAM/DCP AES-GCM, LittleFS Config, UHDR XTS mount).
#
# Usage (from parent CMakeLists.txt):
#   add_subdirectory(firmware/uhdr_key)
#   target_link_libraries(np_application PRIVATE np_uhdr_key)

cmake_minimum_required(VERSION 3.20)

project(np_uhdr_key C)

# ── Toolchain guard ────────────────────────────────────────────────────────────
# Only required for the cross-compiled library; the host test target below is
# built without cross-compilation.
if(NOT NP_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "This project requires the ARM cross-compiler toolchain.\n"
        "Pass -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm-none-eabi.cmake")
endif()

# ── Sources ────────────────────────────────────────────────────────────────────
set(UHDR_KEY_SOURCES
    src/np_uhdr_key.c
    src/np_uhdr_profile.c   # NP-FW-EMMC-002 §C.8: per-person key store
    src/np_uhdr_seal.c      # NP-FW-EMMC-002 §C.8.7: per-file sealing
    src/np_uhdr_export.c    # NP-FW-EMMC-002 §C.8.8: export, import, list
    src/np_uhdr_export_receipts.c  # the export receipts (NP-FW-HUB-001 §4.7.4 step 10), cleared by the link layer
)

# ── Cross-compiled static library (target firmware) ─────────────────────────────
if(CMAKE_CROSSCOMPILING)
    add_library(np_uhdr_key STATIC ${UHDR_KEY_SOURCES})

    target_include_directories(np_uhdr_key
        PUBLIC  include
                ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include  # np_crypto.h, via np_uhdr_export.h
        PRIVATE ${NP_PLATFORM_INCLUDE_DIRS}
    )

    set(CPU_FLAGS
        -mcpu=cortex-m7
        -mthumb
        -mfpu=fpv5-d16
        -mfloat-abi=hard
    )

    target_compile_options(np_uhdr_key PRIVATE
        ${CPU_FLAGS}
        -std=c11
        -Wall
        -Wextra
        -Werror
        -Wno-unused-parameter
        -O2
        -ffunction-sections
        -fdata-sections
        -fno-common
        -ffreestanding
        -fstack-usage
    )
endif()

# ── Host test build (NOT cross-compiled) ────────────────────────────────────────
# Exercises the provision/unlock/background/change-credential lifecycle and the
# security invariants using the NPTEST_HOST HAL stubs in np_uhdr_key.c.  The
# stubs model Argon2id/AES-GCM with np_crypto SHA-256 so the wrap authenticates.
if(NP_BUILD_TESTS)
    add_executable(np_uhdr_key_tests
        tests/np_uhdr_key_tests.c
        src/np_uhdr_key.c
    )
    target_include_directories(np_uhdr_key_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
    )
    target_compile_options(np_uhdr_key_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST
    )
    target_link_libraries(np_uhdr_key_tests PRIVATE np_crypto)
endif()

# Per-person key store (NP-FW-EMMC-002 §C.8; OI-PRIV-34).  Links both sources:
# the TRNG / Argon2id / hw_bind / GCM host stubs live in np_uhdr_key.c, the
# slot table and recovery-KDF stubs in np_uhdr_profile.c.
if(NP_BUILD_TESTS)
    add_executable(np_uhdr_profile_tests
        tests/np_uhdr_profile_tests.c
        src/np_uhdr_key.c
        src/np_uhdr_profile.c
    )
    target_include_directories(np_uhdr_profile_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
    )
    target_compile_options(np_uhdr_profile_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST
    )
    target_link_libraries(np_uhdr_profile_tests PRIVATE np_crypto)
endif()

# Per-file sealing (NP-FW-EMMC-002 §C.8.7; OI-PRIV-34).  Needs the key-store
# and key stubs as well: a file is sealed under an open profile.
if(NP_BUILD_TESTS)
    add_executable(np_uhdr_seal_tests
        tests/np_uhdr_seal_tests.c
        src/np_uhdr_key.c
        src/np_uhdr_profile.c
        src/np_uhdr_seal.c
    )
    target_include_directories(np_uhdr_seal_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
    )
    target_compile_options(np_uhdr_seal_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST
    )
    target_link_libraries(np_uhdr_seal_tests PRIVATE np_crypto)
endif()

# Export, import and the profile list (NP-FW-EMMC-002 §C.8.8; OI-PRIV-34).
# Links the key store and sealing as well: the tests seal real files under a
# profile, export them, import them on a second host "helmet" and read them
# back after the recovery code re-binds the profile.
if(NP_BUILD_TESTS)
    add_executable(np_uhdr_export_tests
        tests/np_uhdr_export_tests.c
        src/np_uhdr_key.c
        src/np_uhdr_profile.c
        src/np_uhdr_seal.c
        src/np_uhdr_export.c
        src/np_uhdr_export_receipts.c
    )
    target_include_directories(np_uhdr_export_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
    )
    target_compile_options(np_uhdr_export_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST
    )
    target_link_libraries(np_uhdr_export_tests PRIVATE np_crypto)
endif()
