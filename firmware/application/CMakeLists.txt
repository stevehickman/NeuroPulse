# NeurOne SW-02 Application — CMake build
# Target: ST STM32N657 (Cortex-M55), Secure state, FreeRTOS
# Document: NP-SW-CI-001 §4.8 (phase 8, closes OI-SWCI-21), §4.16, NP-FW-HUB-001
#
# Produces np_application.elf / .bin / .hex — the SW-02 image a boot loader copies
# into RAM and jumps to.  Before this target existed the cross-build
# archived thirteen static libraries and linked one ELF (the bootloader), so
# nothing verified that SW-02 links at all.
#
# THE IMAGE IS NOT RUNNABLE.  Its platform layer is firmware/platform/, which
# traps rather than driving hardware, and np_bootloader stops before it loads
# anything (NP-SW-CI-001 §4.18.4).  src/np_app_main.c says so in a string inside
# the binary.

cmake_minimum_required(VERSION 3.20)

# ── Host tests: every address, clock and cache statement against its source ──
# Before the cross-compile guard, because they need no ARM toolchain: they read
# text files and first-party headers.
if(NP_BUILD_TESTS)
    set(NP_ST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/stm32n6)

    # Both linker scripts against ST's device header and against each other, and
    # np_config.h (the bootloader's include/) against them.
    add_executable(np_app_link_agreement_tests
        tests/np_app_link_agreement_tests.c)
    target_include_directories(np_app_link_agreement_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../bootloader/include)
    target_compile_options(np_app_link_agreement_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_compile_definitions(np_app_link_agreement_tests PRIVATE
        NP_BOOTLOADER_LD_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../bootloader/linker/bootloader_stm32n657.ld"
        NP_APPLICATION_LD_PATH="${CMAKE_CURRENT_SOURCE_DIR}/linker/app_stm32n657.ld"
        NP_ST_DEVICE_H_PATH="${NP_ST_DIR}/Include/stm32n657xx.h")

    # The core clock the image assumes (NP-SW-CI-001 §4.11, OI-SWCI-41).
    # FreeRTOSConfig.h is included so the PREPROCESSOR resolves
    # configCPU_CLOCK_HZ's two branches as the target build does.
    add_executable(np_app_clock_agreement_tests
        tests/np_app_clock_agreement_tests.c)
    target_compile_options(np_app_clock_agreement_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_include_directories(np_app_clock_agreement_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../hub_control/include)
    target_compile_definitions(np_app_clock_agreement_tests PRIVATE
        NP_APP_MAIN_C_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/np_app_main.c")

    # The L1 cache state, declared against established (§4.14, OI-SWCI-45).
    add_executable(np_app_cache_agreement_tests
        tests/np_app_cache_agreement_tests.c)
    target_compile_options(np_app_cache_agreement_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_include_directories(np_app_cache_agreement_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_compile_definitions(np_app_cache_agreement_tests PRIVATE
        NP_APP_MAIN_C_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/np_app_main.c"
        NP_APP_CACHE_C_PATH="${CMAKE_CURRENT_SOURCE_DIR}/src/np_app_cache.c"
        NP_ST_SYSTEM_C_PATH="${NP_ST_DIR}/Source/Templates/system_stm32n6xx_s.c"
        NP_ST_STARTUP_S_PATH="${NP_ST_DIR}/Source/Templates/gcc/startup_stm32n657xx.s")

    # The 600 MHz clock setup, on a model of the clock controller (§4.17).
    add_executable(np_clock_n657_tests
        tests/np_clock_n657_tests.c)
    target_compile_options(np_clock_n657_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_include_directories(np_clock_n657_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include)
    target_compile_definitions(np_clock_n657_tests PRIVATE
        NP_APP_CMAKE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt")
    return()
endif()

if(NOT CMAKE_CROSSCOMPILING)
    return()
endif()

# ── Vendored ST device layer (SOUP: firmware/vendor/stm32n6/VERSION) ─────────
set(NP_STM32N6_DIR  ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/stm32n6)
set(NP_CMSIS6_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/cmsis6_core/Include)

add_executable(np_application
    src/np_app_main.c
    # The empty __libc_init_array() ST's startup file calls (§4.16).
    src/np_app_startup.c
    # DTCM-resident data (NP-SW-CI-001 §4.12, closes OI-SWCI-42): defines ucHeap
    # in .dtcm_bss under configAPPLICATION_ALLOCATED_HEAP and clears that region,
    # because ST's startup clears only one.
    src/np_app_dtcm.c
    # The L1 cache state this image is built for (§4.14, closes OI-SWCI-45):
    # I-cache on, D-cache OFF.  Halts at the top of main() if the D-cache is on.
    src/np_app_cache.c
    ${NP_STM32N6_DIR}/Source/Templates/system_stm32n6xx_s.c
    ${NP_STM32N6_DIR}/Source/Templates/gcc/startup_stm32n657xx.s
)

# ST's file takes the crystal's frequency from HSE_VALUE and otherwise assumes one.
set_source_files_properties(${NP_STM32N6_DIR}/Source/Templates/system_stm32n6xx_s.c
    PROPERTIES COMPILE_OPTIONS "-include;np_board_clock.h")

# CMake gives a cross-compiled executable no suffix, so without this the target
# produces a file named `np_application` while every document calls it
# `np_application.elf` — and a CI step globbing '*.elf' then reports on nothing
# and exits 0.  That is OI-SWCI-35, found on the safety-MCU leg in phase 7; it
# is not repeated here.
set_target_properties(np_application PROPERTIES SUFFIX ".elf")

target_include_directories(np_application PRIVATE
    include
    ${CMAKE_CURRENT_SOURCE_DIR}/../hub_control/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include
    # np_sw02_platform_hal.h declares np_platform_clock_init() (OI-SWCI-41) and
    # includes np_accel_shdr.h for the seams that carry SHDR record types.  The
    # alternative was an `extern` line for the clock seam in np_app_main.c,
    # which is precisely the single-declaration defect OI-SWCI-40 records.
    ${CMAKE_CURRENT_SOURCE_DIR}/../shdr/include
)

# SYSTEM so -Wall -Wextra -Werror stays in force on first-party code while the
# vendored headers' own diagnostics are suppressed — the same treatment
# firmware/safety_mcu gives the CMSIS headers.
target_include_directories(np_application SYSTEM PRIVATE
    ${NP_STM32N6_DIR}/Include
    ${NP_STM32N6_DIR}/Include/Templates   # partition_stm32n657xx.h
    ${NP_CMSIS6_DIR}
)

target_compile_definitions(np_application PRIVATE STM32N657xx)

target_compile_options(np_application PRIVATE
    ${NP_MAIN_CPU_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:-std=c11>
    -Wall
    -Wextra
    -Werror
    -O2
    -ffunction-sections
    -fdata-sections
    -fno-common
    -ffreestanding
)

# ── Link ──────────────────────────────────────────────────────────────────────
#
# --whole-archive on the first-party libraries is what makes this target worth
# having.  Without it, ld pulls only the archive members that resolve an
# already-undefined symbol, so a module nothing references contributes no
# objects and its unresolved platform seams are never demanded — the link goes
# green having checked a subset of SW-02.  That is the same shape as OI-SWCI-21
# itself, one level down: a check that passes because it never looked.  With it,
# every SW-02 translation unit is in the link and every symbol any of them
# references has to resolve.
#
# --gc-sections still runs afterwards and drops what the entry point cannot
# reach, so forcing the objects in costs image size only for code that is
# genuinely reachable.  Symbol resolution happens first, which is why the two
# are not in conflict.
set(NP_APP_LIBS
    np_hub_control
    np_pbm
    np_hrv_biofeedback
    np_zone_announce
    np_cervical_vns
    np_sloreta_hdtdcs
    np_edf
    np_factory_reset
    np_uhdr_key
    np_accel_shdr
    np_ota_state
    np_crypto
    np_freertos
    np_platform
)

# ── no_std Rust from common/npps-boot (CLAUDE.md §22) ─────────────────────────
# The retained store's seal, the transfer secret's digest and the module
# reference (REQ-FWHUB-149, -145, -141).  The same crate and flags as the
# bootloader's archive (firmware/bootloader/CMakeLists.txt), built apart from it
# with the `retained` feature: in one archive, the AES-256-GCM changed what the
# compiler inlined in the bootloader and left panic paths in it (measured
# 2026-12-31: 8 KB more, and three panic symbols its CI job refuses).
find_program(CARGO cargo REQUIRED)
set(NP_APP_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../common)
set(NP_APP_RUST_DIR   ${CMAKE_BINARY_DIR}/npps-boot-app)
set(NP_APP_RUST_LIB   ${NP_APP_RUST_DIR}/thumbv8m.main-none-eabihf/bootloader/libneurone_npps_boot.a)
file(GLOB NP_APP_RUST_SOURCES CONFIGURE_DEPENDS ${NP_APP_COMMON_DIR}/npps-boot/src/*.rs)
add_custom_command(
    OUTPUT ${NP_APP_RUST_LIB}
    COMMAND ${CMAKE_COMMAND} -E env "RUSTFLAGS=-C target-cpu=cortex-m55"
            ${CARGO} build --locked
                --manifest-path ${NP_APP_COMMON_DIR}/Cargo.toml
                -p neurone-npps-boot --features c-abi,retained
                --target thumbv8m.main-none-eabihf --profile bootloader
                --target-dir ${NP_APP_RUST_DIR}
    DEPENDS ${NP_APP_RUST_SOURCES}
            ${NP_APP_COMMON_DIR}/npps-boot/Cargo.toml
            ${NP_APP_COMMON_DIR}/Cargo.toml
            ${NP_APP_COMMON_DIR}/Cargo.lock
    COMMENT "Building common/npps-boot (no_std Rust) for the application"
    VERBATIM
)
add_custom_target(np_application_npps_boot DEPENDS ${NP_APP_RUST_LIB})
add_dependencies(np_application np_application_npps_boot)

target_link_libraries(np_application PRIVATE
    -Wl,--whole-archive
    ${NP_APP_LIBS}
    -Wl,--no-whole-archive
    m
    # After the C libraries.  Rust's compiler_builtins also defines cosf, memcpy
    # and the double helpers, and an archive searched first supplies them: placed
    # before `m`, it replaced newlib's in the whole image (measured 2026-12-31).
    c
    gcc
    ${NP_APP_RUST_LIB}
)

set(NP_APP_LINKER_SCRIPT
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/app_stm32n657.ld")

target_link_options(np_application PRIVATE
    ${NP_MAIN_CPU_FLAGS}
    -T ${NP_APP_LINKER_SCRIPT}
    -nostartfiles                   # the vendored startup is the entry, not crt0
    # No --specs=nosys.specs, and its absence is measured rather than assumed.
    # The Class C leg needs libnosys because its link pulls in newlib's reent
    # machinery; this image does not — it uses newlib only for memcpy/memset/
    # memcmp and sinf/cosf/sqrtf, none of which touch a syscall.  Adding the
    # spec anyway links libnosys and produces four "_close/_lseek/_read/_write
    # is not implemented and will always fail" link warnings for stubs nothing
    # reaches.  Measured 2026-09-01: with the spec, 4 warnings; without it,
    # 0 warnings and a byte-identical image (text 47,899 / data 304 /
    # bss 162,132 either way).  Carrying a spec whose only effect is warnings is
    # how a build learns to have warnings.
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -Wl,-Map=${CMAKE_BINARY_DIR}/np_application.map
)
set_target_properties(np_application PROPERTIES
    LINK_DEPENDS ${NP_APP_LINKER_SCRIPT})

# ── Post-build artifacts ──────────────────────────────────────────────────────
find_program(OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(SIZE    arm-none-eabi-size    REQUIRED)

add_custom_command(TARGET np_application POST_BUILD
    COMMAND ${OBJCOPY} -O binary
            $<TARGET_FILE:np_application>
            ${CMAKE_BINARY_DIR}/np_application.bin
    COMMAND ${OBJCOPY} -O ihex
            $<TARGET_FILE:np_application>
            ${CMAKE_BINARY_DIR}/np_application.hex
    COMMAND ${SIZE} --format=sysv $<TARGET_FILE:np_application>
    COMMENT "Generating np_application.bin and np_application.hex")
