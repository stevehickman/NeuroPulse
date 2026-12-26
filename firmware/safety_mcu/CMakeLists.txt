# NeurOne Safety MCU Firmware — CMake Build
# Target: STMicroelectronics STM32G071 (Cortex-M0+, 64 MHz)
# Document: NP-SW-001 Rev 1 — SW-01 Class C firmware
#           NP-FW-EMMC-001 Rev 1 §4.2, NP-FMEA-001 Rev 1
#
# IEC 62304 Class C — safety-critical; MISRA C:2012 mandatory.
# Safety MCU owns all stimulation GPIO enable lines (10 since NP-HW-HUB-001
# Rev 3 §7.2 collapsed the five per-zone PBM enables to one cranial enable).
# SPI slave to i.MX RT1062 main processor; 200ms heartbeat, 1.5s watchdog.
#
# ── SW-01 Modules (NP-SW-001 Rev 1 §4.1) ─────────────────────────────────────
#   SW01-M01  np_gpio_mgr          — stimulation GPIO owner (10 lines; one
#                                     cranial PBM line since NP-HW-HUB-001 §7.2)
#   SW01-M02  np_spi_watchdog      — 200ms heartbeat + 1.5s watchdog cutoff
#   SW01-M03  np_charge_monitor    — per-electrode charge accumulator (40µC/cm²)
#   SW01-M04  np_thermal_interlock — NTC sense-domain thermal cutoff (62°C junction)
#   SW01-M05  np_cardiac_interlock — cervical VNS cardiac rhythm monitor
#   SW01-M06  np_impedance_check   — pre-session contact impedance verification
#   SW01-M07  np_session_sig       — Ed25519 session descriptor signature gate
#   SW01-M08  np_fault_latch       — non-volatile fault latch in backup SRAM
#   SW01-M09  np_nv_state          — cardiac-cutoff state persisted in flash across power-on
#                                    resets (NP-SW-FAULTMSG-001 P1, OI-FAULTMSG-01)
#   SW01-M10  np_tier_identity     — signed OTP tier identity; withholds every T2 enable
#                                    line on a unit that is not T2 (REQ-UPG-01, OI-UPG-01)
#   SW01-M12  np_proto_keys        — the MCU's own list of enrolled protocol-signing keys,
#                                    enrolled only on a physical action it senses
#                                    (NP-FW-HUB-001 §7.3, OI-FWHUB-49)
#
# ── Platform contract ─────────────────────────────────────────────────────────
#   include/np_safety_hal.h is the SINGLE declaration point for all 30 np_hal_*
#   platform symbols (NP-SW-CI-001 §4.4.1, closes OI-SWCI-18).  Every module
#   above and every host-test double includes it, so a signature change is a
#   compile error at both ends rather than silent cross-TU UB.  It declares
#   only — no implementation exists (Defect E, §4.4, OI-SWCI-17).
#
# ── Build ─────────────────────────────────────────────────────────────────────
#   cmake -B build/safety_mcu firmware/safety_mcu \
#         -DCMAKE_TOOLCHAIN_FILE=../cmake/stm32g071.cmake \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/safety_mcu
#
# Produces:
#   np_safety_mcu.elf  — ELF with debug info
#   np_safety_mcu.bin  — raw binary for SPI flash via main processor DFU
#   np_safety_mcu.hex  — Intel HEX for STM32CubeProgrammer
#
# NOTE: Safety MCU firmware is NEVER updated via automated OTA.
#       Update requires explicit user confirmation + per-page SPI flash with
#       readback verification per NP-FW-EMMC-001 Rev 1 §8.4.

cmake_minimum_required(VERSION 3.20)

project(np_safety_mcu C ASM)

option(NP_BUILD_TESTS "Build host-native unit tests (no ARM toolchain needed)" OFF)

# ── Host unit tests (NP_BUILD_TESTS=ON) ───────────────────────────────────────
# Tests exercise the SPI protocol structs, NP_SAFETY_STATUS_SIG_PENDING
# lifecycle logic, and charge monitor logic without requiring ARM
# cross-compilation or SPI hardware.
# OI-SW01-M07-01 CLOSED — sig cmd frame tests.
# OI-CHARGE-01   CLOSED — ext frame + charge monitor tests.
if(NP_BUILD_TESTS)
    # Helper macro to apply common host-test properties
    macro(np_host_test target)
        target_include_directories(${target} PRIVATE include)
        set_target_properties(${target} PROPERTIES
            C_STANDARD          11
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS        OFF
        )
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endmacro()

    # np_safety_spi_proto_tests: SPI frame struct tests (sig cmd + ext heartbeat)
    # np_hub_enable_mirror.c is a test-only TU that reads the hub-only constants
    # (electrode areas, audio enable) so the proto test can pin them.
    add_executable(np_safety_spi_proto_tests
        tests/np_safety_spi_proto_tests.c
        tests/np_hub_enable_mirror.c
    )
    np_host_test(np_safety_spi_proto_tests)

    # np_charge_monitor_tests: SW01-M03 charge density limit logic
    add_executable(np_charge_monitor_tests
        tests/np_charge_monitor_tests.c
        src/np_charge_monitor.c
    )
    np_host_test(np_charge_monitor_tests)

    # np_thermal_interlock_tests: SW01-M04 NTC cutoff.  Covers the §7.2 change
    # that every cranial thermal sense domain now cuts the single
    # NP_SAFETY_EN_PBM_CRANIAL bit — the retired `~(1U << ch)` expression cut
    # nothing for domains 1-4 once bits 1-4 became reserved.
    add_executable(np_thermal_interlock_tests
        tests/np_thermal_interlock_tests.c
        src/np_thermal_interlock.c
    )
    np_host_test(np_thermal_interlock_tests)
    # libm: the test recomputes the NTC table from its circuit (OI-SIMFW-24).
    # The firmware itself does no floating point; only the test links it.
    target_link_libraries(np_thermal_interlock_tests m)

    # np_impedance_report_tests: SW01-M06 per-electrode CVNS impedance report
    # for the hub cross-validation (OI-CVNS-HUB-11).
    add_executable(np_impedance_report_tests
        tests/np_impedance_report_tests.c
        src/np_impedance_check.c
    )
    np_host_test(np_impedance_report_tests)

    # np_fault_latch_privacy_tests: SW01-M08 privacy-gated read marshalling —
    # tick_ms/count → SHDR, tick_ms suppressed for cardiac faults
    # (CLAUDE.md §13.4, NP-FW-EMMC-001 §12).  NPTEST_HOST drops the .fault_latch
    # Mach-O section attribute so the source builds host-native.
    add_executable(np_fault_latch_privacy_tests
        tests/np_fault_latch_privacy_tests.c
        src/np_fault_latch.c
    )
    np_host_test(np_fault_latch_privacy_tests)
    target_compile_definitions(np_fault_latch_privacy_tests PRIVATE NPTEST_HOST)

    # np_cardiac_interlock_tests: SW01-M05 cervical VNS cardiac rhythm interlock —
    # baseline arming, ±15 BPM cutoff, FMEA-M05-02 signed-delta underflow guard,
    # 30 s re-enable lockout, conservative pre-baseline hold (NP-FW-CVNS-001 §5).
    # Distinct from np_cvns_fai_tests, which covers the MAIN PROCESSOR module on
    # the other side of the SPI boundary.
    add_executable(np_cardiac_interlock_tests
        tests/np_cardiac_interlock_tests.c
        src/np_cardiac_interlock.c
        src/np_spi_watchdog.c
    )
    np_host_test(np_cardiac_interlock_tests)

    # np_hal_platform_tests: the SW-01 platform layer itself (phase 7,
    # OI-SWCI-17).  The SEVENTH Class C target — NP_SAFETY_TEST_COUNT moves
    # 6 → 7 in safety-mcu-ci.yml and build-all.yml, which is why that count
    # lives in an env var and not in a job `name:` (NP-SW-CI-001 §6.7).
    #
    # Compiles the REAL platform sources against the plain-C register file in
    # platform/np_hal_fake_regs.h.  Linking np_safety_mcu.elf proves the 25
    # np_hal_* symbols exist; it proves nothing about polarity, and
    # np_safety_hal.h is explicit that a driver with inverted polarity
    # "compiles clean, links clean, and inverts every stimulation enable line".
    # This target is what makes that statement false for this repository.
    #
    # np_thermal_interlock.c is linked in deliberately: the ADC fail-safe
    # direction is a claim about a static table in THAT file, so it is verified
    # by driving the real interlock rather than by reading the table.
    #
    # Only drivers WITHOUT a hardware handshake are here.  Clock, ADC and
    # impedance are excluded because a fake that always reports "ready" would
    # exercise the happy path and skip every timeout branch while reading as
    # coverage — see np_hal_fake_regs.h.
    add_executable(np_hal_platform_tests
        tests/np_hal_platform_tests.c
        platform/np_hal_pin.c
        platform/np_hal_gpio.c
        platform/np_hal_spi.c
        platform/np_hal_otp.c
        platform/np_hal_iwdg.c
        platform/np_hal_proto_key.c   # OI-FWHUB-49: false until a pin is named
        src/np_thermal_interlock.c
    )
    np_host_test(np_hal_platform_tests)
    target_include_directories(np_hal_platform_tests PRIVATE platform)
    target_compile_definitions(np_hal_platform_tests PRIVATE NP_HAL_HOST_TEST)

    # np_gpio_mgr_tests: SW01-M01 / SW01-M02 cutoff path (NP-FMEA-001 OI-FMEA-11).
    # The ELEVENTH Class C target: NP_SAFETY_TEST_COUNT moves 10 → 11 in
    # safety-mcu-ci.yml and build-all.yml, and NP_SAFETY_TESTS gains gpio_mgr
    # in all three workflows.  NP-FMEA-001 scored FMEA-M01-01, -M01-05 and
    # -M02-05 on verification that did not exist: np_gpio_mgr.c, the only
    # writer of the ten enable lines, was in no host-test target, and neither
    # was np_spi_watchdog_check().  np_hal_gpio_write_pin() is a recording
    # double (the fake register file keeps one BSRR per port and cannot see nine
    # sequential port-B writes); the driver's own polarity stays asserted
    # against the real source by np_hal_platform_tests.  GPIOA/GPIOB resolve
    # through a force-included test header, so no Class C source is edited.
    add_executable(np_gpio_mgr_tests
        tests/np_gpio_mgr_tests.c
        src/np_gpio_mgr.c
        src/np_spi_watchdog.c
    )
    np_host_test(np_gpio_mgr_tests)
    target_compile_options(np_gpio_mgr_tests PRIVATE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/tests/np_gpio_mgr_test_ports.h)

    # np_nv_state_tests: SW01-M09 — the cardiac-cutoff state persisted in flash
    # across power-on resets (NP-SW-FAULTMSG-001 P1, OI-FAULTMSG-01).  The
    # EIGHTH Class C target: NP_SAFETY_TEST_COUNT moves 7 → 8 in
    # safety-mcu-ci.yml and build-all.yml, and NP_SAFETY_TESTS gains nv_state in
    # all three workflows.  Drives the real record log over a NOR-rules RAM
    # double of the two NV pages, with torn writes and interrupted rotations
    # injected.  platform/np_hal_nv.c is NOT here — it waits on BSY, and a fake
    # that is never busy would read as coverage of branches it never takes.
    add_executable(np_nv_state_tests
        tests/np_nv_state_tests.c
        src/np_nv_state.c
    )
    np_host_test(np_nv_state_tests)

    # np_proto_keys_tests: SW01-M12 — the MCU's own protocol-key list, its
    # enrolment window, and the session-signature gate that verifies with it
    # (NP-FW-HUB-001 §7.3, OI-FWHUB-49).  The TWELFTH Class C target:
    # NP_SAFETY_TEST_COUNT moves 11 → 12 in safety-mcu-ci.yml and build-all.yml,
    # and NP_SAFETY_TESTS gains proto_keys in all three workflows.  Drives the
    # real key list over a NOR-rules RAM double of the two PKEY pages, and the
    # real np_session_sig.c against np_crypto with Monocypher-signed sessions.
    # platform/np_hal_nv.c is NOT here, for the reason given for nv_state above.
    add_executable(np_proto_keys_tests
        tests/np_proto_keys_tests.c
        src/np_proto_keys.c
        src/np_session_sig.c
    )
    np_host_test(np_proto_keys_tests)
    target_link_libraries(np_proto_keys_tests PRIVATE np_crypto)
    target_include_directories(np_proto_keys_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher)
    target_compile_definitions(np_proto_keys_tests PRIVATE NP_PROTO_KEYS_HOST_TEST)

    # np_tier_identity_tests: SW01-M10 — the signed tier identity and the T2
    # enable gate (NP-REG-UPG-001 §7.5, REQ-UPG-01/-02, OI-UPG-01).  The NINTH
    # and TENTH Class C targets: NP_SAFETY_TEST_COUNT moves 8 → 10 in
    # safety-mcu-ci.yml and build-all.yml, and NP_SAFETY_TESTS gains
    # tier_identity and tier_identity_nokey in all three workflows.
    # Links the REAL np_crypto verifier and signs its records with Monocypher's
    # signer under a test key pair compiled in via NP_TIER_AUTHORITY_PUBKEY_INIT,
    # so "verifies" means RFC 8032 verifies — not a stub that returns 0.
    #
    # np_tier_identity_nokey_tests: the TENTH Class C target (8 → 10 with the
    # one above).  The same test source built WITHOUT the key override — the
    # all-zero placeholder the image ships with until the key ceremony
    # (OI-UPG-08).  A separate binary because the key is a compile-time
    # constant: it proves the placeholder fails closed, which a keyed build
    # cannot show.
    foreach(np_tier_target np_tier_identity_tests np_tier_identity_nokey_tests)
        add_executable(${np_tier_target}
            tests/np_tier_identity_tests.c
            src/np_tier_identity.c
        )
        np_host_test(${np_tier_target})
        target_link_libraries(${np_tier_target} PRIVATE np_crypto)
        target_include_directories(${np_tier_target} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher)
    endforeach()
    target_compile_options(np_tier_identity_tests PRIVATE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/tests/np_tier_test_key.h)
    target_compile_definitions(np_tier_identity_nokey_tests PRIVATE
        NP_TIER_TEST_NOKEY)

    return()
endif()

# ── Toolchain guard ────────────────────────────────────────────────────────────
if(NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "Safety MCU requires the ARM cross-compiler toolchain.\n"
        "Pass -DCMAKE_TOOLCHAIN_FILE=../cmake/stm32g071.cmake\n"
        "or build host unit tests with -DNP_BUILD_TESTS=ON.")
endif()

# ── STM32G071 device define ────────────────────────────────────────────────────
# STM32G071xx selects the device header out of the CMSIS family header, and is
# also the gate on the #include in np_safety_config.h — it is set here, below the
# NP_BUILD_TESTS return(), so it is a cross-build-only define by construction.
#
# USE_HAL_DRIVER is deliberately NOT defined.  stm32g0xx.h ends with
#   #if defined (USE_HAL_DRIVER)
#    #include "stm32g0xx_hal.h"
#   #endif
# so defining it demands the ST HAL, which OI-SWCI-06 resolved NOT to vendor
# (NP-SW-CI-001 §9.4: every vendored file is Class C SOUP surface, and this
# firmware makes zero HAL_* and zero LL_* calls).  It was set before any device
# header existed in-tree, so it had never been load-bearing; it is now.
add_compile_definitions(
    STM32G071xx
)

# ── Sources ───────────────────────────────────────────────────────────────────
set(SAFETY_SOURCES
    startup/startup_stm32g071xx.s
    src/np_safety_main.c
    src/np_gpio_mgr.c
    src/np_spi_watchdog.c
    src/np_charge_monitor.c
    src/np_thermal_interlock.c
    src/np_cardiac_interlock.c
    src/np_impedance_check.c
    src/np_session_sig.c
    src/np_proto_keys.c
    src/np_fault_latch.c
    src/np_nv_state.c
    src/np_tier_identity.c
)

# ── SW-01 platform layer (phase 7 — closes Defect E / OI-SWCI-17) ─────────────
# The STM32G071 register drivers behind the 30 np_hal_* symbols declared in
# include/np_safety_hal.h.  Before phase 7 there were none, and the image had
# never linked (NP-SW-CI-001 §4.4).
#
# A SEPARATE VARIABLE, not appended into SAFETY_SOURCES, so the two lists stay
# individually visible: SAFETY_SOURCES is the Class C application modules that
# the six host tests also exercise natively, PLATFORM_SOURCES is target-only
# register code that no host test can compile as-is.  The distinction matters
# when reading which translation units the compile gate covers.
#
# Both go into np_safety_mcu_objs, so `--target np_safety_mcu_objs` still means
# "every Class C TU compiles for STM32G071" — the property phase 4 gates — and
# now covers the platform layer too.
set(PLATFORM_SOURCES
    platform/np_hal_pin.c
    platform/np_hal_clock.c
    platform/np_hal_gpio.c
    platform/np_hal_adc.c
    platform/np_hal_spi.c
    platform/np_hal_rpeak.c
    platform/np_hal_impedance.c
    platform/np_hal_otp.c
    platform/np_hal_nv.c       # also the PKEY pages (np_hal_pkey_*, OI-FWHUB-49)
    platform/np_hal_proto_key.c   # the enrolment action input; false until a pin is named
    platform/np_hal_iwdg.c     # IWDG — NP-RISK-002 OI-RISK2-05 (adds 2 np_hal_* symbols)
)

# ── CPU flags (Cortex-M0+, no FPU) ────────────────────────────────────────────
set(CPU_FLAGS
    -mcpu=cortex-m0plus
    -mthumb
    -mfloat-abi=soft
)

# ── Shared crypto library (OI-SW01-M07-02 CLOSED) ─────────────────────────────
# np_crypto provides np_ed25519_verify, np_sha256, np_sha512, np_crc32.
# Backed by Monocypher 4.0.2 (RFC 8032, SHA-512) — see firmware/crypto/.
# CMAKE_C_FLAGS_INIT (set by stm32g071.cmake) already carries -mcpu=cortex-m0plus
# so np_crypto compiles with the correct CPU flags without any extra step here.
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../crypto
                 ${CMAKE_CURRENT_BINARY_DIR}/np_crypto_build)

# ── Compilation unit ──────────────────────────────────────────────────────────
# Every Class C translation unit, compiled for STM32G071 — and nothing else.
# Split out of the executable so COMPILING and LINKING are separately buildable
# targets.  That split was forced between phases 4 and 7 by Defect E
# (NP-SW-CI-001 §4.4): 24 first-party np_hal_* symbols were undefined, so only
# compilation could succeed and CI gated it alone rather than being held hostage
# to an unrelated open defect.
#
# PHASE 7 CLOSED DEFECT E — the platform layer exists (PLATFORM_SOURCES above)
# and the image links, so CI now gates the LINK.  The object library is KEPT
# rather than folded back into the executable, for two reasons that outlived the
# defect: it keeps "compiles" and "links" separately diagnosable when a build
# breaks, and §8's traceability matrix carries them as two distinct requirement
# rows that want two distinct pieces of evidence.
#
# `cmake --build <dir> --target np_safety_mcu_objs` remains buildable; the gated
# CI step is now the default target, which links np_safety_mcu.
add_library(np_safety_mcu_objs OBJECT ${SAFETY_SOURCES} ${PLATFORM_SOURCES})

target_include_directories(np_safety_mcu_objs PRIVATE include platform)

# Vendored CMSIS SOUP — two components, two upstreams, two records:
#   ../vendor/cmsis_core       ARM CMSIS-Core(M) 5.6.0 from CMSIS_5 @ 5.9.0
#   ../vendor/cmsis_device_g0  ST CMSIS-Device STM32G0 @ v1.4.5
# See each directory's VERSION and NP-SW-001 §9.5/§9.6.
#
# SYSTEM, so the -Wall -Wextra -Werror below stays fully in force on first-party
# code while diagnostics from the vendored headers are suppressed.  This is the
# header-only analogue of the -w the Monocypher precedent puts on SOUP *sources*;
# no warning is disabled repo-wide and no first-party file loses a diagnostic.
target_include_directories(np_safety_mcu_objs SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/cmsis_core/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/cmsis_device_g0/Include
)

# Usage requirements only (np_crypto's headers, for np_session_sig.c).  Linking
# np_crypto into the image stays on the executable target below.
target_link_libraries(np_safety_mcu_objs PRIVATE np_crypto)

# C standard: enforce C11 without GNU extensions (MISRA C:2012 requires this).
set_target_properties(np_safety_mcu_objs PROPERTIES
    C_STANDARD          11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF
)

target_compile_options(np_safety_mcu_objs PRIVATE
    ${CPU_FLAGS}
    -Wall
    -Wextra
    -Werror
    -O2
    -ffunction-sections
    -fdata-sections
    -fno-common
    -ffreestanding
    -fstack-usage
    # MISRA C:2012 advisory checks (full enforcement via MISRA tool at G2 gate)
    #
    # -Wno-unused-parameter was carried here with the note "remove after HAL
    # stubs filled in".  Phase 7 filled them in, so it is removed: the platform
    # layer uses every parameter it declares, and the suppression's only
    # remaining effect would be to hide a genuinely ignored argument in a Class C
    # interlock — precisely the diagnostic that matters most in a driver whose
    # `channel` and `state` parameters decide whether stimulation is enabled.
)

# ── Firmware image ─────────────────────────────────────────────────────────────
# Links the objects above plus np_crypto.  UNBLOCKED AT PHASE 7: Defect E
# (NP-SW-CI-001 §4.4, OI-SWCI-17) is closed — the platform layer in platform/
# defines all 30 np_hal_* symbols — and this target is what CI gates on.
#
# Producing it also required fixing the .fault_latch placement in
# startup/stm32g071_flash.ld, which had never linked either: a SECOND link
# blocker that had been invisible behind Defect E because nothing ever reached
# the linker script.  See the comment there.
add_executable(np_safety_mcu $<TARGET_OBJECTS:np_safety_mcu_objs>)

# ── The `.elf` suffix is load-bearing, not cosmetic ────────────────────────────
# CMake gives a cross-compiled executable NO suffix by default, so this target
# produced a file literally named `np_safety_mcu` — while the header of this
# file (and every document describing the build) says it produces
# `np_safety_mcu.elf`.  Nothing had ever noticed, because nothing had ever
# linked.
#
# It matters because of how image size gets checked in CI.  The established
# pattern in firmware-cross-build.yml is
#
#     find build/cross -name '*.elf' | xargs -r arm-none-eabi-size
#
# and `find` matching nothing, piped to `xargs -r`, EXITS 0.  A size step
# written that way against a suffix-less binary is precisely the "step that
# always passed while proving nothing" that NP-SW-CI-001 §6.5 refused to leave
# in place at phase 4.  Setting the suffix makes the artifact match its
# documented name, and phase 7's restored size step additionally asserts the
# file count rather than trusting the glob (§6.7).
#
# NOTE, and NOT fixed here because it is the Class B leg's scope: np_bootloader
# has the same mismatch — it documents `np_bootloader.elf`, sets no suffix, and
# firmware-cross-build.yml's `Report image size` step has therefore been
# reporting on zero files since it was written.  Recorded as OI-SWCI-35.
set_target_properties(np_safety_mcu PROPERTIES SUFFIX ".elf")

target_link_libraries(np_safety_mcu PRIVATE np_crypto)

# -specs=nano.specs / -specs=nosys.specs are NOT repeated here.  They are already
# in CMAKE_EXE_LINKER_FLAGS_INIT in firmware/cmake/stm32g071.cmake, which is the
# single source for them; naming them again put each on the link line twice.
# ARM GNU 14.2.1 rejects the repeat outright —
#   nano.specs: attempt to rename spec 'link' to already defined spec 'nano_link'
# — so the duplication was a latent build break, not a harmless one.  It had
# never been reachable: the link is downstream of Defect A, which stopped this
# firmware at compile time, so nothing had linked it since the duplication
# landed.  Same defect shape as Defect C (NP-SW-CI-001 §4.3): one value, two
# places to write it.  Deduplicated rather than version-guarded.
target_link_options(np_safety_mcu PRIVATE
    ${CPU_FLAGS}
    -T${CMAKE_CURRENT_SOURCE_DIR}/startup/stm32g071_flash.ld
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/np_safety_mcu.map
)

# ── Post-build: binary and hex ─────────────────────────────────────────────────
add_custom_command(TARGET np_safety_mcu POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:np_safety_mcu>
            ${CMAKE_CURRENT_BINARY_DIR}/np_safety_mcu.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:np_safety_mcu>
            ${CMAKE_CURRENT_BINARY_DIR}/np_safety_mcu.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:np_safety_mcu>
    COMMENT "Generating np_safety_mcu.bin and np_safety_mcu.hex"
)
