# NeurOne Firmware — Root Super-Project
# Document: NP-FW-HUB-001 Rev 1 (docs/np_fw_hub_001.md — authored 2026-09-13
#           against this tree, closing OI-DOC-01), NP-FW-EMMC-001 Rev 1,
#           NP-SW-001 Rev 1
#
# Aggregates all main-processor (ST STM32N657) firmware modules and the
# bootloader (NP-SW-CI-001 §4.16, §4.18).
# The STM32G071 safety MCU has its own separate project in firmware/safety_mcu/.
#
# ── Build modes ──────────────────────────────────────────────────────────────
#
# Cross-compiled (requires ARM GNU toolchain):
#   cmake -B build/firmware \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/firmware
#
# Host unit tests (no ARM toolchain required):
#   cmake -B build/host-tests -DNP_BUILD_TESTS=ON
#   cmake --build build/host-tests
#   ctest --test-dir build/host-tests --output-on-failure
#
# Safety MCU (separate toolchain, separate build):
#   cmake -B build/safety_mcu firmware/safety_mcu \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/stm32g071.cmake \
#         -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/safety_mcu
#
# ── Module inventory (NP-SW-001 Rev 1) ───────────────────────────────────────
#
# SW-02 (Class B) — main processor firmware modules:
#   firmware/vendor/freertos/ — vendored FreeRTOS-Kernel V11.3.0 SOUP (SW-02 RTOS)
#   firmware/vendor/littlefs/ — vendored littlefs v2.11.3 SOUP (SW-02 storage,
#                                 NP-SW-001 §9.4, OI-LFS-01).  Pinned, built, and
#                                 as of OI-LFS-02 anomaly-evaluated and
#                                 power-loss tested (NP-SOUP-LFS-001 Rev 3 §11,
#                                 §12).  STILL CALLED BY NOTHING — the
#                                 OI-LOG-05..07 HAL seams are unimplemented, and
#                                 the L-1…L-4 results are against the
#                                 struct lfs_config contract, not against the
#                                 eMMC behind it (OI-LFS-07).
#   firmware/bootloader/      — dual-bank OTA bootloader, Ed25519, DFU
#                                 (NP-SW-CI-001 §4.18: links, and refuses to
#                                 boot until its drivers are written)
#   firmware/hub_control/     — FreeRTOS hub control (module registry, session
#                                 runner, session log, safety SPI heartbeat)
#   firmware/pbm/      — 1064nm smart zone module detection + drive
#   firmware/hrv_biofeedback/ — HRV+taVNS biofeedback protocol library
#   firmware/zone_announce/   — zone-module insertion FSM → companion-app notify
#                                 (module-status GATT characteristic).  The Rev 1
#                                 bone-conduction insertion cue is retired: it
#                                 fired with the helmet off the head, so it could
#                                 never be heard.  See the header of
#                                 src/np_zone_announce.c and docs/superseded/np_fw_za_001.md.
#   firmware/sloreta_hdtdcs/  — sLORETA-guided HD-tDCS (T2)
#   firmware/cervical_vns/    — Cervical VNS main-processor side (T2)
#   firmware/edf/             — EDF+ privacy header writer/validator
#   firmware/factory_reset/   — Device factory reset (eMMC SANITIZE + TRNG)
#   firmware/uhdr_key/        — Two-layer UHDR key scheme (UKMD + WKMD)
#   firmware/shdr/            — SHDR accelerometer processing: the §G standing
#                                 rule (two derived booleans) plus the §H
#                                 characterisation programme, whose window is
#                                 denominated in records rather than calendar
#                                 time because this device has no clock that
#                                 survives a disconnect.
#
# SW-01 (Class C) — Safety MCU firmware:
#   firmware/safety_mcu/      — STM32G071 bare-metal, separate build
#
# SW-02 (Class B) — the platform layer and the image that links it
# (NP-SW-CI-001 §4.8, phase 8, closes OI-SWCI-21):
#   firmware/vendor/stm32n6/  — vendored ST STM32N657 device layer SOUP
#                                 (NP-SW-001 §9.4): device header, SystemInit,
#                                 GCC startup; vendor/cmsis6_core/ beside it.
#   firmware/platform/        — the SW-02 platform layer.  A TRAP for every
#                                 seam the device does not drive yet: it halts,
#                                 which stops the SPI heartbeat, which makes
#                                 the safety MCU cut all stimulation.  The
#                                 count is NP_SW02_PLATFORM_SYMBOL_COUNT in
#                                 np_sw02_platform_hal.h, asserted by
#                                 cmake/np_platform_census.cmake; the driven
#                                 seams (np_platform_emmc.c, today over a driver
#                                 that fails every call, and np_platform_trng.c)
#                                 are outside it.  Its purpose is to make the
#                                 driver gap countable, not to stand in for
#                                 drivers.
#   firmware/application/     — np_application.elf, the SW-02 image the
#                                 boot loader will copy into RAM.  IT LINKS; IT
#                                 DOES NOT RUN, and says so in a string inside
#                                 the binary.
#
# ── Host-test modules ─────────────────────────────────────────────────────────
# Modules with NP_BUILD_TESTS host targets:
#   firmware/crypto/          → np_crypto_tests (SHA-256/512, CRC-32, Ed25519)
#   firmware/edf/             → np_edf_tests
#   firmware/factory_reset/   → np_factory_reset_tests
#   firmware/uhdr_key/        → np_uhdr_key_tests  (NP-FW-EMMC-002 §C)
#                             → np_uhdr_profile_tests (NP-FW-EMMC-002 §C.8)
#                             → np_uhdr_seal_tests (NP-FW-EMMC-002 §C.8.7)
#                             → np_uhdr_export_tests (NP-FW-EMMC-002 §C.8.8)
#   firmware/shdr/            → np_accel_shdr_tests (NP-FW-EMMC-002 §G/§H)
#   firmware/ota/             → np_ota_tests  (OTA state CRC + rollback logic)
#   firmware/safety_mcu/      → np_safety_spi_proto_tests (OI-SW01-M07-01)
#                             → np_charge_monitor_tests   (OI-CHARGE-01)
#                             → np_thermal_interlock_tests (SW01-M04 NTC cutoff, NP-HW-HUB-001 §7.2)
#                             → np_impedance_report_tests (OI-CVNS-HUB-11)
#                             → np_fault_latch_privacy_tests (fault-latch privacy gate)
#                             → np_cardiac_interlock_tests (SW01-M05 Class C cardiac interlock)
#   firmware/hub_control/     → np_cvns_reenable_tests    (OI-CVNS-HUB-01)
#                             → np_log_backend_tests      (OI-LOG-01..04)
#                             → np_transport_tests        (OI-HUB-MAIN-01)
#                             → np_mod_cvns_tests         (hub ↔ CVNS library)
#                             → np_cvns_fault_summary_tests (NP-SW-FAULTMSG-001 §9.6)
#                             → np_gatt_server_tests      (OI-WA-03 GATT server + warranty token)
#                             → np_consumables_tests      (OI-ACC-08 CONSUMABLE_STATUS producer)
#                             → np_module_usage_tests     (REQ-FWHUB-93 per-module running totals)
#                             → np_shdr_content_tests     (REQ-FWHUB-98 general-SHDR content gate)
#                             → np_shdr_record_tests      (REQ-FWHUB-125..127 the SHDR fleet record)
#                             → np_transfer_secret_tests  (REQ-FWHUB-145, -146 the transfer secret)
#                             → np_retained_store_tests   (REQ-FWHUB-148 the store a reset leaves alone)
#                             → np_retained_driver_tests  (REQ-FWHUB-149 its place, its seal, and a reset past it)
#                             → np_prediction_store_tests (REQ-FWHUB-150 the fleet's predicted faults)
#                             → np_pairing_table_tests    (REQ-FWHUB-94..96 the OI-SIMFW-71 pairing table)
#                             → np_pairing_reset_tests    (REQ-FWHUB-103 the physical pairing reset)
#                             → np_module_map_tests       (hex zone-module addressing/NVRAM map)
#                             → np_socket_layouts_tests   (REQ-FWHUB-64: socket table by hardware version)
#                             → np_hexmap_inventory_tests (OI-HEXMAP-02 tile UID + inventory)
#                             → np_protocol_tests         (hub protocol v2 socket-mask targets)
#                             → np_mod_stim_tests         (BES/tACS + tDCS slot dispatch)
#                             → np_mod_eeg_tests          (OI-SIMFW-16 EEG lost stop reported and retried)
#                             → np_mod_vns_tests          (OI-SIMFW-17 VNS contact confirmation, non-finite impedance)
#                             → np_mod_audio_tests        (OI-SIMFW-19 audio volume range, EEG-adaptive mode gate)
#                             → np_audio_synth_tests      (REQ-AUDIO-29 isochronic synthesis)
#                             → np_mod_intranasal_tests   (OI-SIMFW-21 intranasal partial failure fails closed)
#                             → np_mod_vns_tests         (OI-SIMFW-17 VNS contact confirmation, non-finite impedance)
#                             → np_mod_visual_tests       (OI-FWHUB-26 goggle Hall edge interrupt)
#                             → np_module_registry_tests  (OI-FWHUB-16 accessory rescan)
#                             → np_session_lease_tests    (OI-FWHUB-17 detect/session exclusion)
#                             → np_runner_load_tests      (np_runner_load admission order, REQ-FWHUB-62)
#                             → np_runner_run_tests       (np_runner_run loop: stops, shutdown order, pause, REQ-FWHUB-63)
#                             → np_pbm_socket_telem_tests (OI-FWHUB-10 socket dose metering + tile health)
#                             → np_socket_dispatch_tests  (OI-FWHUB-01 socket dispatch)
#                             → np_chan_decl_tests        (OI-MMSOCK-02 electrode-geometry declarations)
#                             → np_stim_xcheck_tests      (OI-FMEA-09 commanded-vs-delivered cross-check)
#                             → np_stim_xcheck_nonfinite_tests (OI-SIMFW-31 non-finite reading, built -ffast-math)
#   firmware/zone_announce/   → np_zone_announce_tests    (module-status frame encoder)
#                             → np_zone_notify_tests      (app-notify dispatch)
#   firmware/pbm/      → np_pbm_session_desc_tests (NP-SES-1064-001 v5 wire format)
#   firmware/hrv_biofeedback/ → np_hrv_session_tests  (OI-HRV-05 taVNS config gate)
#   firmware/cervical_vns/    → np_cvns_fai_tests         (FAI CV01..CV06, cardiac interlock)
#   firmware/sloreta_hdtdcs/  → np_hd_fai_tests           (FAI montage + sLORETA algorithm)
#   firmware/vendor/freertos/ → np_freertos_smoke_tests   (kernel + config, POSIX port)
#   firmware/vendor/littlefs/ → np_lfs_config_tests       (SOUP hashes + config +
#                              EMMC-FS-01 instance; target lives in hub_control
#                              because the configuration does)
#                             → np_lfs_powerloss_tests   (OI-LFS-02: power-loss
#                              injection against claims L-1…L-4 over the
#                              EMMC-FS-01 instance, swept across every
#                              medium-touching op under three tear models,
#                              falsified in both directions)
#                             → np_cfg_store_tests       (Rev 4 §13: the Config
#                              store's caller rules; #1205 reproduced and stopped)
#                             → np_lfs_log_instance_tests (Rev 4 §13.1: UHDR/SHDR
#                              instances, real geometry; ECR-EMMC-002 evidence)
#   firmware/bootloader/      → np_bootloader_mem_tests   (freestanding memcpy/memset —
#                              NP-SW-CI-001 §4.2)
#                             → np_bootloader_app_image_tests (OCRAM staging limit +
#                              linker-script agreement, NP-SW-CI-001 §4.3)
#                              np_mem.c and np_app_image.c ONLY; the rest of the
#                              bootloader is device firmware with no host-executable
#                              surface and stays cross-compile-only.
#
# Every module listed above must also appear in the `paths:` filters of the
# workflow that owns its host tests, or edits to it run no CI.  Ownership is
# split by IEC 62304 class (NP-SW-CI-001 §5.0.1 — the workflows are
# self-contained because `needs:` only works within one workflow):
#   firmware/safety_mcu/  → .github/workflows/safety-mcu-ci.yml        (10 targets, Class C)
#   everything else above → .github/workflows/firmware-cross-build.yml (32 targets, Class B)
# 10 + 32 = 42 (re-derived with `ctest -N` at OI-UPG-01; it read "27" and
# "8 + 29 = 37" against a real 8 + 32 before that).  .github/workflows/build-all.yml re-checks that partition weekly
# and fails if a target ever belongs to neither list.
# (This line has been wrong more often than right, which is the argument against
#  keeping a count in a comment at all.  It read "6 + 21 = 27" until 2026-08-12
#  and was stale by two even then; the 2026-08-12 correction to "7 + 22 = 29"
#  was itself already stale, because np_pbm_cal_bridge_tests had taken Class B
#  to 23.  Phase 8's np_app_link_agreement_tests took it to 24, phase 9's
#  np_bootloader_flexram_tests to 25, np_app_clock_agreement_tests
#  (NP-SW-CI-001 §4.11) to 26, and np_app_cache_agreement_tests
#  (NP-SW-CI-001 §4.14) to 27.  Phase 8 also moved the count in two workflows and
#  left build-all.yml's NP_TOTAL_TEST_COUNT at 30 against a real 31 — phase 9
#  found and corrected that, and recorded why it stayed invisible (OI-SWCI-10: a
#  red build-all is surfaced nowhere).  The
#  AUTHORITATIVE values are the NP_*_TEST_COUNT env vars in build-all.yml and
#  firmware-cross-build.yml, which are asserted against a live ctest
#  enumeration.  This comment is not, and a reader who needs the number should
#  go there.)
# (firmware-host-tests.yml was absorbed into the two above and retired —
#  NP-SW-CI-001 §5.0.1, OI-SWCI-09.)

cmake_minimum_required(VERSION 3.20)

# ── Project declaration ───────────────────────────────────────────────────────
# The project language depends on whether we're building for a host or the MCU.
# Both use C; C++ is not used in this firmware.
project(neurone_firmware C ASM)

# ── Global options ─────────────────────────────────────────────────────────────
option(NP_BUILD_TESTS  "Build host-native unit tests (no ARM toolchain needed)" OFF)
option(NP_BUILD_SIM    "Also build the host-only firmware-in-the-loop simulator layer (NP-SIM-FW-001); run by simulator-ci.yml, never linked into a device image" OFF)
option(NP_BUILD_BOOTLOADER "Include the bootloader in the build"               ON)

# ── Toolchain guard (cross-compiled modules) ──────────────────────────────────
if(NOT NP_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "This firmware must be built with the ARM cross-compiler toolchain.\n"
        "Pass -DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake\n"
        "or build only host unit tests with -DNP_BUILD_TESTS=ON.")
endif()

# An unset variable expands to nothing, so a toolchain file that does not define
# the main processor's flags would build every module for the compiler's default.
if(CMAKE_CROSSCOMPILING AND NOT NP_MAIN_CPU_FLAGS)
    message(FATAL_ERROR
        "NP_MAIN_CPU_FLAGS is not set: configure with "
        "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake")
endif()

# ── Platform include paths (ST device layer + FreeRTOS) ──────────────────────────────
# Both SDKs are vendored in-tree under the NP-SW-CI-001 §9 decision:
#   vendor/freertos/   FreeRTOS-Kernel V11.3.0   (SOUP: NP-SW-001 §9.4)
#   vendor/stm32n6/    ST cmsis-device-n6 1.4.0  (SOUP: NP-SW-001 §9.4)
#   vendor/cmsis6_core/ CMSIS-Core(M) 6.1 — core_cm55.h.  Never add
#                      vendor/cmsis_core/ here: it is CMSIS 5, for SW-01, and
#                      its headers have the same names.
#
# Until 2026-09-01 the device layer's entry was an empty stub with a "← append MCUX SDK
# path" marker, and the reason it survived so long is worth keeping: the
# cross-build had ZERO missing-header errors without it, because SW-02 was
# stubbed rather than calling into a platform layer at all. A missing include
# path is invisible while nothing includes anything from it.
#
# The per-module CMakeLists files consume NP_PLATFORM_INCLUDE_DIRS as a list.
# Normal (directory-scope) set, not CACHE: a CACHE set() is ignored when the
# cache already holds a value, which would silently pin a stale include list on
# reconfigure. This runs before the add_subdirectory() calls, so subdirectories
# inherit it.
if(CMAKE_CROSSCOMPILING)
    set(NP_PLATFORM_INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/freertos/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/freertos/portable/GCC/ARM_CM55_NTZ/non_secure
        ${CMAKE_CURRENT_SOURCE_DIR}/hub_control/include   # FreeRTOSConfig.h
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/stm32n6/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/cmsis6_core/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/include      # np_sw02_platform_hal.h
    )
endif()

# ── Host unit-test build ───────────────────────────────────────────────────────
if(NP_BUILD_TESTS)
    enable_testing()

    add_subdirectory(crypto)
    add_subdirectory(edf)
    add_subdirectory(factory_reset)
    add_subdirectory(uhdr_key)     # NP-FW-EMMC-002 §C: two-layer UHDR key
    add_subdirectory(shdr)         # NP-FW-EMMC-002 §G/§H: SHDR accelerometer
    add_subdirectory(ota)
    add_subdirectory(safety_mcu)  # OI-SW01-M07-01: SPI frame tests
                                  # OI-CHARGE-01:   charge monitor tests
    add_subdirectory(vendor/littlefs) # NP-SW-001 §9.4: littlefs v2.11.3 SOUP.
                                  # Before hub_control: np_lfs_config_tests
                                  # links np_littlefs.
    add_subdirectory(hub_control) # OI-CVNS-HUB-01: CVNS re-enable manager tests
    add_subdirectory(zone_announce) # module-status frame encoder (app notify path)
    add_subdirectory(pbm)  # NP-SES-1064-001 v5: session descriptor wire format
    add_subdirectory(hrv_biofeedback) # OI-HRV-05 / OI-SWCI-05: taVNS config gate
    add_subdirectory(cervical_vns)   # NP-FW-CVNS-001 §9: main-processor FAI item
                                  # suite (FAI-CV01..CV03 software limbs). NOT the
                                  # Class C cardiac interlock -- that is
                                  # safety_mcu/tests/np_cardiac_interlock_tests.c.
    add_subdirectory(sloreta_hdtdcs) # NP-FW-HD-001: montage + sLORETA FAI suite
    if(NP_BUILD_SIM)
        add_subdirectory(platform_sim) # NP-SIM-FW-001 §8 step 1 (REQ-SIMFW-01: host only)
    endif()
    add_subdirectory(vendor/freertos) # NP-SW-001 §9.4: FreeRTOS kernel smoke test
    add_subdirectory(application) # NP-SW-CI-001 §4.8: the two linker scripts
                                  # must agree about the staging reservation.
    add_subdirectory(bootloader)  # NP-SW-CI-001 §4.2: freestanding memcpy/memset.
                                  # ONLY the np_mem.c primitives have a host
                                  # test — the rest of the bootloader is device
                                  # firmware with no host-executable surface and
                                  # stays cross-compile-only.

    add_test(NAME np_crypto_tests
        COMMAND np_crypto_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_edf_tests
        COMMAND np_edf_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_factory_reset_tests
        COMMAND np_factory_reset_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_uhdr_key_tests
        COMMAND np_uhdr_key_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_uhdr_profile_tests
        COMMAND np_uhdr_profile_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_uhdr_seal_tests
        COMMAND np_uhdr_seal_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_uhdr_export_tests
        COMMAND np_uhdr_export_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_accel_shdr_tests
        COMMAND np_accel_shdr_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_ota_tests
        COMMAND np_ota_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_safety_spi_proto_tests
        COMMAND np_safety_spi_proto_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_charge_monitor_tests
        COMMAND np_charge_monitor_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_thermal_interlock_tests
        COMMAND np_thermal_interlock_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_impedance_report_tests
        COMMAND np_impedance_report_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_fault_latch_privacy_tests
        COMMAND np_fault_latch_privacy_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_cardiac_interlock_tests
        COMMAND np_cardiac_interlock_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # Seventh Class C target — SW-01 platform layer (NP-SW-CI-001 phase 7,
    # OI-SWCI-17).  Moves the Class C count 6 → 7 and the repo total 27 → 28.
    add_test(NAME np_hal_platform_tests
        COMMAND np_hal_platform_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # Eighth Class C target — SW01-M09 non-volatile safety state
    # (NP-SW-FAULTMSG-001 P1, OI-FAULTMSG-01).  Class C count 7 → 8, total 36 → 37.
    add_test(NAME np_nv_state_tests
        COMMAND np_nv_state_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # Ninth and tenth Class C targets — SW01-M10 tier identity
    # (NP-REG-UPG-001 §7.5, REQ-UPG-01/-02, OI-UPG-01).  Class C count 8 → 10,
    # total 40 → 42.  One source, built with the test authority key and with the
    # shipped all-zero placeholder.
    add_test(NAME np_tier_identity_tests
        COMMAND np_tier_identity_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    add_test(NAME np_tier_identity_nokey_tests
        COMMAND np_tier_identity_nokey_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # Eleventh Class C target — SW01-M01 / SW01-M02 cutoff path
    # (NP-FMEA-001 OI-FMEA-11).  Class C count 10 → 11, total 48 → 49.
    add_test(NAME np_gpio_mgr_tests
        COMMAND np_gpio_mgr_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # Twelfth Class C target — SW01-M12 protocol-key list (NP-FW-HUB-001 §7.3,
    # OI-FWHUB-49).  Class C count 11 → 12.
    add_test(NAME np_proto_keys_tests
        COMMAND np_proto_keys_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_cvns_reenable_tests
        COMMAND np_cvns_reenable_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_module_map_tests
        COMMAND np_module_map_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-64 (a): the socket table by hardware version.
    add_test(NAME np_socket_layouts_tests
        COMMAND np_socket_layouts_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # SWR-SS-05: the paused session clock and the slot tracker.
    add_test(NAME np_session_pause_tests
        COMMAND np_session_pause_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_ramp_plan_tests
        COMMAND np_ramp_plan_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_pause_limit_tests
        COMMAND np_pause_limit_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-85, REQ-FWHUB-86 (OI-PRIV-37): the status indicators and stealth mode.
    add_test(NAME np_status_led_tests
        COMMAND np_status_led_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # SWR-HV-02: the hardware fitting frame written at each session start.
    add_test(NAME np_session_fitting_tests
        COMMAND np_session_fitting_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-HEXMAP-02: the module inventory_fn and the one-socket poll, through
    # the real np_module_map, against simulated tiles.
    add_test(NAME np_hexmap_inventory_tests
        COMMAND np_hexmap_inventory_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-HUB-C06: np_module_map's UID-keyed calibration record reaching a
    # pbm session through the bridge — including the two swap cases
    # (module moves socket / socket changes module) that a socket-keyed store
    # would get wrong.
    add_test(NAME np_pbm_cal_bridge_tests
        COMMAND np_pbm_cal_bridge_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_protocol_tests
        COMMAND np_protocol_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-16: accessory slots re-probed while idle, re-initialised only on
    # a presence/type change, retired zone slots 0-4 refused.
    add_test(NAME np_module_registry_tests
        COMMAND np_module_registry_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-17: module detection kept off a session by exclusion.
    add_test(NAME np_session_lease_tests
        COMMAND np_session_lease_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # np_runner_load(): admission order, and that a refusal leaves nothing behind
    # (REQ-FWHUB-03, REQ-FWHUB-62, REQ-UPG-01).
    add_test(NAME np_runner_load_tests
        COMMAND np_runner_load_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # np_runner_run(): the run loop on a virtual clock (REQ-FWHUB-39, REQ-FWHUB-12, REQ-FWHUB-63).
    add_test(NAME np_runner_run_tests
        COMMAND np_runner_run_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-10: socket-path dose metering, the UHDR socket record, the SHDR
    # per-session counts and the idle tile health pass (NP-FW-HUB-001 §6.8).
    add_test(NAME np_pbm_socket_telem_tests
        COMMAND np_pbm_socket_telem_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_mod_stim_tests
        COMMAND np_mod_stim_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-67 / -69 / -70 / -71: the photoparoxysmal detector, its "cannot see" rule and its policy (synthetic signals).
    add_test(NAME np_cardiac_sens_tests
        COMMAND np_cardiac_sens_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-100: the working-environment record (NP-FW-NVRAM-001 §8.5.1).
    add_test(NAME np_work_env_tests
        COMMAND np_work_env_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_session_hold_tests
        COMMAND np_session_hold_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_ppx_config_tests
        COMMAND np_ppx_config_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_ppx_tests
        COMMAND np_ppx_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_ppx_roles_tests
        COMMAND np_ppx_roles_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-SIMFW-21 / REQ-NASAL-15: the intranasal driver leaves nothing emitting after a partly applied command.
    add_test(NAME np_mod_intranasal_tests
        COMMAND np_mod_intranasal_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-26 / REQ-FWHUB-21: the goggle Hall edge interrupt (NP-FW-HUB-001 §8.6).
    # OI-SIMFW-17 / REQ-VNSC-07: the auricular VNS driver refuses a non-finite impedance.
    # OI-SIMFW-16 / REQ-FWEEG-01: the EEG driver reports a lost stop and retries it.
    add_test(NAME np_mod_eeg_tests
        COMMAND np_mod_eeg_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_mod_vns_tests
        COMMAND np_mod_vns_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-SIMFW-19 / REQ-AUDIO-19, REQ-AUDIO-18: the audio driver's level ceiling and adaptive-mode gate.
    add_test(NAME np_mod_audio_tests
        COMMAND np_mod_audio_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-AUDIO-29: the isochronic synthesis, a carrier gated at a pulse rate.
    add_test(NAME np_audio_synth_tests
        COMMAND np_audio_synth_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_mod_visual_tests
        COMMAND np_mod_visual_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-01: socket-indexed dispatch — all-or-nothing placement/power/
    # driver admission, cranial-gate ownership, and the closed production
    # power governor (OI-FWHUB-09).
    add_test(NAME np_socket_dispatch_tests
        COMMAND np_socket_dispatch_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PBMCH-03: the socket path's per-channel disable latch
    # (NP-FW-PBM1064-001 §6.5) — a base tile's latched channel at setpoint 0,
    # held across re-drive and stop, released only at session load.
    add_test(NAME np_mod_pbm_chlatch_tests
        COMMAND np_mod_pbm_chlatch_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-MMSOCK-02: the electrode areas, waveform classes and geometry gates
    # the runner declares to the safety MCU (NP-FW-HUB-001 §5.4).
    add_test(NAME np_chan_decl_tests
        COMMAND np_chan_decl_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FMEA-09 / FMEA-M03-02: delivered stimulation current above commanded
    # raises one SHDR divergence flag per channel per session.
    add_test(NAME np_stim_xcheck_tests
        COMMAND np_stim_xcheck_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-SIMFW-31 / REQ-FWHUB-41: a non-finite delivered reading counts as an
    # excess when the check is built with the device's -ffast-math.
    add_test(NAME np_stim_xcheck_nonfinite_tests
        COMMAND np_stim_xcheck_nonfinite_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-11 / -17 / -18: heartbeat session_status, requested mask and
    # the session-signature command frame.
    add_test(NAME np_safety_spi_tests
        COMMAND np_safety_spi_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_log_backend_tests
        COMMAND np_log_backend_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_transport_tests
        COMMAND np_transport_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-LFS-01.  The vendored littlefs bytes against the SHA-256 in its own
    # SOUP record, the build-time configuration against what that record says a
    # reviewer may rely on, and the EMMC-FS-01 instance against its validator —
    # with every single-field perturbation required to be rejected.
    # Moves the Class B count 27 → 28 and the repo total 34 → 35.
    add_test(NAME np_lfs_config_tests
        COMMAND np_lfs_config_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-LFS-02.  The other half: NeurOne's own power-loss injection against
    # claims L-1…L-4, swept across every medium-touching op of each commit
    # sequence under three tear models, and falsified in both directions —
    # unsafe orderings must be CAUGHT, and every armed cut must be seen to fire.
    # Moves the Class B count 28 → 29 and the repo total 35 → 36.
    add_test(NAME np_lfs_powerloss_tests
        COMMAND np_lfs_powerloss_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-SOUP-LFS-001 Rev 4 §13.  The caller rules §11 found the applicable
    # littlefs anomalies depend on (OI-LFS-06/-08/-09), and the UHDR/SHDR
    # instances on their real geometry (OI-LFS-05).  Moves the Class B count
    # 32 → 34 and the repo total 42 → 44.
    add_test(NAME np_cfg_store_tests
        COMMAND np_cfg_store_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    add_test(NAME np_lfs_log_instance_tests
        COMMAND np_lfs_log_instance_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_mod_cvns_tests
        COMMAND np_mod_cvns_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-SW-FAULTMSG-001 §9.6: the hub's cervical offline-fault summary — the
    # CVNS_FAULT_STATUS frame (byte-compared with the apps' parser fixture),
    # per-user scope, the persisted blob and the two ATT write handlers.
    # Moves the Class B count 29 → 30 and the repo total 37 → 38.
    add_test(NAME np_cvns_fault_summary_tests
        COMMAND np_cvns_fault_summary_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-WA-03 / GitHub #381: the BLE GATT server — the published table (UUIDs
    # compared with the apps' strings), ATT access rules, long reads, the
    # warranty token's provision-once / never-regenerate rule, and the three
    # cervical fault-summary rows end to end.
    add_test(NAME np_gatt_server_tests
        COMMAND np_gatt_server_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-ACC-08 (#381): the CONSUMABLE_STATUS producer.
    add_test(NAME np_consumables_tests
        COMMAND np_consumables_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-93: the per-module running totals.
    add_test(NAME np_module_usage_tests
        COMMAND np_module_usage_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-98: the general-SHDR content gate.
    add_test(NAME np_shdr_content_tests
        COMMAND np_shdr_content_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-125..127: the SHDR fleet record's writer and its golden records (NP-FW-HUB-001 §6.12, OI-FLEET-02).
    add_test(NAME np_shdr_record_tests
        COMMAND np_shdr_record_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-145, REQ-FWHUB-146: the transfer secret and the hand-over its commit owes (NP-FW-HUB-001 §6.13, OI-PRIV-119).
    add_test(NAME np_transfer_secret_tests
        COMMAND np_transfer_secret_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-148: the store a factory reset leaves alone (NP-FW-NVRAM-001 §3.6, OI-PRIV-127).
    add_test(NAME np_retained_store_tests
        COMMAND np_retained_store_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-149, -155: the same store on the card and under its seal, with a factory reset run past it.
    add_test(NAME np_retained_driver_tests
        COMMAND np_retained_driver_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-149 (b), (c): the application's own hardware key, the seal's.
    add_test(NAME np_app_key_tests
        COMMAND np_app_key_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-150: the fleet's predicted faults kept on the helmet (NP-FW-HUB-001 §6.14, OI-PRIV-126).
    add_test(NAME np_prediction_store_tests
        COMMAND np_prediction_store_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-FWHUB-94, -95, -96 (NP-FW-HUB-001 §2.6, OI-SIMFW-71): the pairing table.
    add_test(NAME np_pairing_table_tests
        COMMAND np_pairing_table_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    # REQ-FWHUB-103 (NP-FW-HUB-001 §2.6): the physical pairing reset.
    add_test(NAME np_pairing_reset_tests
        COMMAND np_pairing_reset_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    # REQ-FWHUB-102, REQ-FWHUB-101 (c): the factory-reset command (NP-FW-HUB-001 §4.7, OI-PRIV-27).
    add_test(NAME np_reset_cmd_tests
        COMMAND np_reset_cmd_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    # REQ-FWHUB-139: the profile-unlock command (NP-FW-HUB-001 §4.9, OI-PRIV-34 of NP-PRIV-ANALYSIS-004).
    add_test(NAME np_profile_cmd_tests
        COMMAND np_profile_cmd_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_zone_notify_tests
        COMMAND np_zone_notify_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_zone_announce_tests
        COMMAND np_zone_announce_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_pbm_session_desc_tests
        COMMAND np_pbm_session_desc_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-FW-HRV-001 OI-HRV-05; answers NP-SW-CI-001 OI-SWCI-05.  The first HRV
    # host target.  Moves the Class B count 38 → 39 and the repo total 49 → 50.
    add_test(NAME np_hrv_session_tests
        COMMAND np_hrv_session_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_cvns_fai_tests
        COMMAND np_cvns_fai_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_hd_fai_tests
        COMMAND np_hd_fai_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_bootloader_mem_tests
        COMMAND np_bootloader_mem_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_bootloader_app_image_tests
        COMMAND np_bootloader_app_image_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-UINT16-01.  The DFU download length bound and the dTD token (np_dfu_block.h).
    # Moves the Class B count 63 -> 64 and the repo total 74 -> 75.
    add_test(NAME np_bootloader_dfu_block_tests
        COMMAND np_bootloader_dfu_block_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-11.  Firmware anti-rollback in
    # both install verify paths.  Moves the Class B count 64 -> 65 and the repo total 75 -> 76.
    add_test(NAME np_bootloader_rollback_tests
        COMMAND np_bootloader_rollback_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-27 (NP-PRIV-ANALYSIS-004 H7).  The eMMC SANITIZE sequence (np_emmc_sanitize.h).
    # Moves the Class B count 65 -> 66 and the repo total 76 -> 77.
    add_test(NAME np_bootloader_sanitize_tests
        COMMAND np_bootloader_sanitize_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-27 (g) (NP-PRIV-ANALYSIS-004), REQ-SW02-17.  The eMMC erase range check
    # (np_emmc_erase_range.h).  Moves the Class B count 71 -> 72 and the repo total 82 -> 83.
    add_test(NAME np_bootloader_erase_range_tests
        COMMAND np_bootloader_erase_range_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-RESET-01, REQ-SW02-18.  The eMMC command protocol: identification, CMD6 with
    # its status check, and erase (np_emmc_proto.h).  Moves the Class B count 77 -> 78
    # and the repo total 88 -> 89.
    add_test(NAME np_bootloader_emmc_proto_tests
        COMMAND np_bootloader_emmc_proto_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-FWHUB-55, REQ-SW02-29, -19.  The STM32N657 eMMC driver on a model of its
    # registers and card.  Replaces np_bootloader_usdhc_clock_tests: counts unchanged.
    add_test(NAME np_emmc_sdmmc_tests
        COMMAND np_emmc_sdmmc_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-RESET-04, REQ-SW02-20.  The STM32N657's random number driver, on a model
    # of the peripheral (np_rng_n657.h).
    # Moves the Class B count 80 -> 81 and the repo total 91 -> 92.
    add_test(NAME np_bootloader_trng_tests
        COMMAND np_bootloader_trng_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-NVRAM-32, REQ-SW02-24 (written in review of #1500).  Power cuts at
    # every step of the bank commit.  Moves the Class B count 87 -> 88 and the
    # repo total 98 -> 99.
    add_test(NAME np_bootloader_bank_commit_cut_tests
        COMMAND np_bootloader_bank_commit_cut_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-15 (d).  The application-side
    # OTA code linked with no rollback-floor store: it links only while that
    # code reads and raises no floor.  Moves the Class B count 84 -> 85 and the
    # repo total 95 -> 96.
    add_test(NAME np_bootloader_ota_app_tests
        COMMAND np_bootloader_ota_app_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-NVRAM-32, REQ-SW02-24 (d).  REQ-SW02-28.  The boot selector's set_bank(),
    # which the bootloader calls before the jump.  Moves the Class B count
    # 86 -> 87 and the repo total 97 -> 98.
    add_test(NAME np_bootloader_boot_selector_tests
        COMMAND np_bootloader_boot_selector_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-16.  The rollback floor on the
    # eMMC's RPMB: frame protocol and store against a fake RPMB device.
    # Moves the Class B count 68 -> 69 and the repo total 79 -> 80.
    add_test(NAME np_bootloader_rpmb_tests
        COMMAND np_bootloader_rpmb_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-07; OI-SW02-01, REQ-SW02-23.  The RPMB key
    # derivation's C entry and the C SHA-256 pinned to the shared core's, against the host
    # build of common/npps-boot.  Moves the Class B count 83 -> 84 and the repo total 94 -> 95.
    add_test(NAME np_bootloader_rpmb_kdf_tests
        COMMAND np_bootloader_rpmb_kdf_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-09, REQ-RPMBK-10.  The STM32N657's RPMB
    # key source (np_rpmb_key_n6.h).  Moves the Class B count 89 -> 90 and the repo total 101 -> 102.
    add_test(NAME np_bootloader_rpmb_key_tests
        COMMAND np_bootloader_rpmb_key_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-SW-CI-001 phase 8, OI-SWCI-21.  The application linker script restates
    # two numbers the bootloader linker script owns; a linker script cannot
    # include another, so this test is what makes the duplication safe.  Moves
    # the Class B count 23 → 24 and the repo total 30 → 31.
    add_test(NAME np_app_link_agreement_tests
        COMMAND np_app_link_agreement_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-SW-CI-001 §4.11, OI-SWCI-41.  FreeRTOSConfig.h and the vendored SDK
    # header each state a core clock, they disagree, and no code establishes
    # either — so this asserts what the disagreement does to every FreeRTOS
    # interval, including the safety heartbeat, and that the boot path still
    # checks the clock instead of assuming it.
    add_test(NAME np_app_clock_agreement_tests
        COMMAND np_app_clock_agreement_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # NP-SW-CI-001 §4.14, OI-SWCI-45.  Three files state what the L1 caches do —
    # np_app_cache.h, the vendored startup that enables one of them, and
    # firmware/vendor/cmsis_core/VERSION — and nothing compared them, which is
    # how four NeurOne documents came to describe a D-cache that SystemInit()
    # has never enabled.
    # Moves the Class B count 26 → 27 and the repo total 33 → 34.
    add_test(NAME np_app_cache_agreement_tests
        COMMAND np_app_cache_agreement_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # REQ-SW02-26.  The 600 MHz clock setup, on a model of the clock controller.
    add_test(NAME np_clock_n657_tests
        COMMAND np_clock_n657_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME np_freertos_smoke_tests
        COMMAND np_freertos_smoke_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    # Backstop against a scheduler hang so a failure reports rather than blocks.
    set_tests_properties(np_freertos_smoke_tests PROPERTIES TIMEOUT 30)

    return()
endif()

# ── Cross-compiled modules ────────────────────────────────────────────────────
# Execution order: bootloader → {libraries} → hub_control links them all.

add_subdirectory(crypto)
add_subdirectory(vendor/freertos)   # np_freertos kernel library (SW-02 RTOS)
add_subdirectory(vendor/stm32n6)    # STM32N657 device layer SOUP + CM55 port: compile check
add_subdirectory(vendor/littlefs)   # np_littlefs storage library (SW-02 SOUP).
                                    # Built, and deliberately reaching no image:
                                    # the OI-LOG-05..07 seams that would call it
                                    # are unimplemented.  See NP-SOUP-LFS-001.


if(NP_BUILD_BOOTLOADER)
    add_subdirectory(bootloader)
endif()

add_subdirectory(ota)
add_subdirectory(zone_announce)
add_subdirectory(hrv_biofeedback)
add_subdirectory(pbm)
add_subdirectory(cervical_vns)
add_subdirectory(sloreta_hdtdcs)
add_subdirectory(edf)
add_subdirectory(factory_reset)
add_subdirectory(uhdr_key)
add_subdirectory(shdr)

add_subdirectory(hub_control)

# ── The SW-02 platform layer and the image that links it ─────────────────────
# NP-SW-CI-001 §4.8 (phase 8, closes OI-SWCI-21).  Order matters: np_platform
# must be configured before np_application, which links it.
#
# hub_control is a STATIC library and is NOT the top-level target — this comment
# used to say it was, and the file it points at said the opposite in its own
# header ("the MCUX SDK HAL is still provided by the parent application
# target").  np_application is that parent, and it did not exist until now.
add_subdirectory(platform)
add_subdirectory(application)
