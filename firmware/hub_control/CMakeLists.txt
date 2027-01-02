# NeurOne Hub Control Program — CMake Build
# Target: ST STM32N657 (Cortex-M55, 600 MHz), FreeRTOS
# Document: NP-FW-HUB-001 Rev 1
#
# Produces a static library (np_hub_control) linked into the main application
# image (alongside FreeRTOS, np_bootloader, np_pbm, np_hrv_biofeedback,
# np_zone_announce, np_sloreta_hdtdcs, np_cervical_vns, and the platform HAL).
#
# Prerequisites:
#   - ARM GNU Toolchain (arm-none-eabi-gcc ≥ 12.3)
#   - CMake ≥ 3.20
#   - Parent project must provide:
#       NP_PLATFORM_INCLUDE_DIRS  — ST device layer + FreeRTOS headers
#       np_pbm             — PBM detection and drive libraries
#       np_hrv_biofeedback        — HRV biofeedback session library
#       np_zone_announce          — Zone module bone-conduction announcement
#       np_cervical_vns           — Cervical VNS safety interlock library
#
# Usage (from parent CMakeLists.txt):
#   add_subdirectory(firmware/hub_control)
#   target_link_libraries(np_application PRIVATE np_hub_control)

cmake_minimum_required(VERSION 3.20)
project(np_hub_control C)

# ── Host unit tests (no ARM toolchain required) ────────────────────────────────
# Build with -DNP_BUILD_TESTS=ON from the firmware super-project.
# np_cvns_reenable is pure C (no FreeRTOS) and host-testable (OI-CVNS-HUB-01).
option(NP_BUILD_TESTS "Build host-native unit tests (no ARM toolchain needed)" OFF)

set(NP_BOOTLOADER_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../bootloader/include)

# np_sw02_platform_hal.h — the single declaration point for the SW-02 platform
# seams this library calls (NP-SW-CI-001 §4.8.4, OI-SWCI-40).  Headers only: the
# np_platform library itself is cross-compile-only and is deliberately NOT linked
# into any host test, because its definitions are traps that halt the process.
# Declaring the seams is what makes drift a compile error; defining them here
# would kill every suite at its first HAL call.  ../shdr/include comes with it —
# np_sw02_platform_hal.h includes np_accel_shdr.h for np_accel_status_t.
set(NP_SW02_PLATFORM_HAL_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../shdr/include
)

if(NP_BUILD_TESTS)
    add_executable(np_cvns_reenable_tests
        tests/np_cvns_reenable_tests.c
        src/np_cvns_reenable.c
    )
    target_include_directories(np_cvns_reenable_tests PRIVATE include)
    target_compile_options(np_cvns_reenable_tests PRIVATE -Wall -Wextra -std=c11)

    # Hexagonal zone-module addressing + NVRAM map (module-redesign study).
    # Pure C, no FreeRTOS; NVRAM I/O behind an injected HAL.
    add_executable(np_module_map_tests
        tests/np_module_map_tests.c
        src/np_module_map.c
    )
    target_include_directories(np_module_map_tests PRIVATE include ../pbm/include)
    target_compile_options(np_module_map_tests PRIVATE -Wall -Wextra -std=c11)

    # REQ-FWHUB-64 (a), OI-FWHUB-27: the socket table by hardware version (generated from
    # hardware/np_socket_map*.json). Real np_module_map.c linked; its persistence seams are doubles.
    add_executable(np_socket_layouts_tests
        tests/np_socket_layouts_tests.c
        src/np_socket_layouts.c
        src/np_socket_layouts.generated.c
        src/np_layout_bind.c
        src/np_module_map.c
    )
    target_include_directories(np_socket_layouts_tests PRIVATE include ../pbm/include)
    target_compile_options(np_socket_layouts_tests PRIVATE -Wall -Wextra -std=c11)

    # REQ-AUDIO-29: the isochronic synthesis, a carrier gated at a pulse rate. Pure C, no HAL.
    add_executable(np_audio_synth_tests
        tests/np_audio_synth_tests.c
        src/np_audio_synth.c
    )
    target_include_directories(np_audio_synth_tests PRIVATE include)
    target_compile_options(np_audio_synth_tests PRIVATE -Wall -Wextra -std=c11)
    target_link_libraries(np_audio_synth_tests PRIVATE m)

    # SWR-SS-05: the paused session clock and the slot tracker. Pure C.
    add_executable(np_session_pause_tests
        tests/np_session_pause_tests.c
        src/np_session_pause.c
    )
    target_include_directories(np_session_pause_tests PRIVATE include)
    target_compile_options(np_session_pause_tests PRIVATE -Wall -Wextra -std=c11)

    # SWR-SS-05: the owner's pause time limit — default, persistence, refusal.
    add_executable(np_pause_limit_tests
        tests/np_pause_limit_tests.c
        src/np_pause_limit.c
    )
    target_include_directories(np_pause_limit_tests PRIVATE include ../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_pause_limit_tests PRIVATE -Wall -Wextra -std=c11)

    # REQ-FWHUB-85, REQ-FWHUB-86 (OI-PRIV-37): what the indicators show, stealth mode and the STEALTH wire. Pure C.
    add_executable(np_status_led_tests
        tests/np_status_led_tests.c
        src/np_status_led.c
    )
    target_include_directories(np_status_led_tests PRIVATE include ../common/include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS})
    target_compile_options(np_status_led_tests PRIVATE -Wall -Wextra -std=c11)

    # SWR-SS-05: the coordinated ramp-up plan. Pure C.
    add_executable(np_ramp_plan_tests
        tests/np_ramp_plan_tests.c
        src/np_ramp_plan.c
    )
    target_include_directories(np_ramp_plan_tests PRIVATE include)
    target_compile_options(np_ramp_plan_tests PRIVATE -Wall -Wextra -std=c11)

    # SWR-HV-02: the hardware fitting frame written at session start — the real
    # module map, simulated tiles.
    add_executable(np_session_fitting_tests
        tests/np_session_fitting_tests.c
        src/np_session_fitting.c
        src/np_module_map.c
    )
    target_include_directories(np_session_fitting_tests PRIVATE include ../pbm/include)
    target_compile_options(np_session_fitting_tests PRIVATE -Wall -Wextra -std=c11)

    # OI-HEXMAP-02: tile identity + element inventory over the socket I2C
    # seam, driving the real np_module_map. The seam is a simulated tile per
    # socket in the test; np_pbm_hal.c is deliberately not linked.
    add_executable(np_hexmap_inventory_tests
        tests/np_hexmap_inventory_tests.c
        src/np_hexmap_inventory.c
        src/np_module_map.c
    )
    target_include_directories(np_hexmap_inventory_tests PRIVATE include ../pbm/include)
    target_compile_options(np_hexmap_inventory_tests PRIVATE -Wall -Wextra -std=c11)

    # PBM calibration bridge: np_module_map's UID-keyed record -> the pbm
    # library's injected provider/resolver (OI-HUB-C06). Needs both include
    # trees, which is exactly why the bridge lives here and not in either library.
    add_executable(np_pbm_cal_bridge_tests
        tests/np_pbm_cal_bridge_tests.c
        src/np_pbm_cal_bridge.c
        src/np_layout_bind.c
        src/np_socket_layouts.c
        src/np_socket_layouts.generated.c
        src/np_module_map.c
        ../pbm/src/np_pbm_session.c
        ../pbm/src/np_pbm_dose.c
        ../pbm/src/np_pbm_drive.c
        ../pbm/src/np_pbm_hal.c
    )
    target_include_directories(np_pbm_cal_bridge_tests PRIVATE include ../pbm/include)
    target_compile_options(np_pbm_cal_bridge_tests PRIVATE -Wall -Wextra -std=c11)
    target_link_libraries(np_pbm_cal_bridge_tests m)

    # NP Hub Protocol v2 command-body grammar: the socket-mask target block that
    # replaced the five-bit zone slot mask. Ed25519 + Config HALs are stubbed in
    # the test, so np_protocol.c links standalone on host.
    add_executable(np_protocol_tests
        tests/np_protocol_tests.c
        src/np_protocol.c
    )
    target_include_directories(np_protocol_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        # OI-TACS-01: np_hd_config.h owns NP_HD_DRIVER_CHANNELS, the driver-side
        # view of the count np_hub_types.h encodes as a wire mask.  This target
        # is the only host test that sees both headers, so it is where the two
        # are asserted equal.
        ${CMAKE_CURRENT_SOURCE_DIR}/../sloreta_hdtdcs/include
    )

    # np_protocol.c hashes the signed portion with np_sha256 before the signature check (OI-FWHUB-48).
    target_link_libraries(np_protocol_tests PRIVATE np_crypto)
    target_compile_options(np_protocol_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # BES/tACS + tDCS slot dispatch. The driver shares silicon across two slots,
    # so the slot is the only thing distinguishing an AC waveform from a DC ramp.
    # OI-FWHUB-01: socket-indexed dispatch. Links the real np_module_map and
    # np_protocol (socket expansion); the PBM socket driver and the safety-SPI
    # requests are test doubles, and so is np_pbm_power_admit() — the test needs
    # an admitting governor to reach the drive path at all. The PRODUCTION
    # governor is linked too, renamed, so the test can also assert that what
    # ships refuses every load (the closed-by-default property is the one that
    # matters, and a `return false` nobody runs is one nobody would notice
    # changing). The rename is test-configuration only: this block returns
    # before the cross build is configured.
    add_executable(np_socket_dispatch_tests
        tests/np_socket_dispatch_tests.c
        src/np_socket_dispatch.c
        src/np_pbm_power_gov.c
        src/np_module_map.c
        src/np_protocol.c
    )
    set_source_files_properties(src/np_pbm_power_gov.c PROPERTIES
        COMPILE_DEFINITIONS "np_pbm_power_admit=np_pbm_power_admit_production")
    target_include_directories(np_socket_dispatch_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )

    # np_protocol.c hashes the signed portion with np_sha256 before the signature check (OI-FWHUB-48).
    target_link_libraries(np_socket_dispatch_tests PRIVATE np_crypto)
    target_compile_options(np_socket_dispatch_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-PBMCH-03 / NP-FW-PBM1064-001 §6.5: the per-channel disable latch on
    # the socket path. np_mod_pbm.c is linked real; its driver, HAL, logging
    # and dose seams are doubles in the test.
    add_executable(np_mod_pbm_chlatch_tests
        tests/np_mod_pbm_chlatch_tests.c
        modules/np_mod_pbm.c
    )
    target_include_directories(np_mod_pbm_chlatch_tests PRIVATE
        include
        ../pbm/include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_pbm_chlatch_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-MMSOCK-02 / NP-FW-HUB-001 §5.4: which electrode areas, waveform
    # classes and geometry gates the runner declares to the safety MCU.
    # Extracted from np_runner_run(), which no host test can reach.
    add_executable(np_chan_decl_tests
        tests/np_chan_decl_tests.c
        src/np_chan_decl.c
    )
    target_include_directories(np_chan_decl_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_chan_decl_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-FWHUB-16: the module registry's single-slot rescan — accessory hot-plug,
    # change-only re-init (no SHDR auth flood), retired zone slots refused.
    # Links the production registry against per-slot driver doubles.
    add_executable(np_module_registry_tests
        tests/np_module_registry_tests.c
        src/np_module_registry.c
    )
    target_include_directories(np_module_registry_tests PRIVATE include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include)
    target_compile_options(np_module_registry_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-FWHUB-17: the session lease that keeps module detection off a session
    # by exclusion (REQ-FWHUB-03).  Pure C; the lock is injected, so the stub
    # lock can observe a claim contending with a probe in progress.
    add_executable(np_session_lease_tests
        tests/np_session_lease_tests.c
        src/np_session_lease.c
    )
    target_include_directories(np_session_lease_tests PRIVATE include)
    target_compile_options(np_session_lease_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # np_runner_load(): the order in which a protocol is admitted or refused, and that a refusal leaves
    # nothing behind (REQ-FWHUB-03, REQ-FWHUB-62, REQ-UPG-01). The REAL runner, lease, protocol parser,
    # session clock, ramp plan and channel declaration are linked; the Ed25519 verifier, the safety MCU,
    # the boot flag, the event group, the kernel calls and every seam the run loop (not the load) uses are
    # doubles. The POSIX port's headers are enough: no kernel function is linked.
    add_executable(np_runner_load_tests
        tests/np_runner_load_tests.c
        src/np_session_runner.c
        src/np_image_floor.c          # REQ-SW02-24 (g): the boot's image-below-the-floor state
        src/np_session_lease.c
        src/np_ppx_policy.c
        src/np_ppx_detect.c           # np_ppx_wipe_signal at session end (REQ-FWHUB-84 (d))
        src/np_protocol.c
        src/np_session_pause.c
        src/np_ramp_plan.c
        src/np_chan_decl.c
    )
    target_include_directories(np_runner_load_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/portable/ThirdParty/GCC/Posix
        ${CMAKE_CURRENT_SOURCE_DIR}/../pbm/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../hrv_biofeedback/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
        ${NP_BOOTLOADER_INCLUDE_DIR}
    )

    # np_protocol.c hashes the signed portion with np_sha256 before the signature check (OI-FWHUB-48).
    target_link_libraries(np_runner_load_tests PRIVATE np_crypto)
    target_compile_definitions(np_runner_load_tests PRIVATE
        NP_FREERTOS_POSIX_HOST _GNU_SOURCE)
    target_compile_options(np_runner_load_tests PRIVATE
        -std=gnu11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_runner_load_tests PRIVATE m)   # np_ppx_detect.c (sqrtf)

    # np_runner_run(): the run loop. The same real sources as np_runner_load_tests; the loop's blocking call
    # (vTaskDelay) is a double that advances a virtual clock and fires scripted moments inside the wait, so
    # a whole session runs in one thread, deterministically (REQ-FWHUB-39, REQ-FWHUB-12, REQ-FWHUB-63).
    add_executable(np_runner_run_tests
        tests/np_runner_run_tests.c
        src/np_session_runner.c
        src/np_image_floor.c          # REQ-SW02-24 (g): the boot's image-below-the-floor state
        src/np_session_lease.c
        src/np_ppx_policy.c
        src/np_ppx_detect.c           # np_ppx_wipe_signal at session end (REQ-FWHUB-84 (d))
        src/np_protocol.c
        src/np_session_pause.c
        src/np_ramp_plan.c
        src/np_chan_decl.c
    )
    target_include_directories(np_runner_run_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/portable/ThirdParty/GCC/Posix
        ${CMAKE_CURRENT_SOURCE_DIR}/../pbm/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../hrv_biofeedback/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
        ${NP_BOOTLOADER_INCLUDE_DIR}
    )

    # np_protocol.c hashes the signed portion with np_sha256 before the signature check (OI-FWHUB-48).
    target_link_libraries(np_runner_run_tests PRIVATE np_crypto)
    target_compile_definitions(np_runner_run_tests PRIVATE
        NP_FREERTOS_POSIX_HOST _GNU_SOURCE)
    target_compile_options(np_runner_run_tests PRIVATE
        -std=gnu11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_runner_run_tests PRIVATE m)   # np_ppx_detect.c (sqrtf)

    # OI-FWHUB-10: socket-path dose metering, the UHDR socket record, the SHDR
    # per-session counts and the idle tile health pass. The logger, its backend
    # host model and the PBM dose model are linked real, so the tests read the
    # bytes each record puts on the medium; the module map, the socket driver
    # and every HAL seam are doubles.
    add_executable(np_pbm_socket_telem_tests
        tests/np_pbm_socket_telem_tests.c
        src/np_pbm_socket_telem.c
        src/np_session_lease.c        # maintenance runs claim the lease per socket
        src/np_session_log.c
        tests/np_port_auth_double.c   # REQ-FWHUB-142: np_log_shdr_zone_auth() notes the verdict (no Config store here)
        tests/np_fault_state_double.c # REQ-FWHUB-151: the logger notes each fault it writes (no Config store here)
        src/np_adaptation_log.c
        src/np_log_backend.c
        ../pbm/src/np_pbm_dose.c
    )
    target_include_directories(np_pbm_socket_telem_tests PRIVATE
        include
        ../pbm/include
        ../hrv_biofeedback/include    # np_log_hrv.h (OI-HRV-03)
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${NP_BOOTLOADER_INCLUDE_DIR}
    )
    target_compile_options(np_pbm_socket_telem_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_pbm_socket_telem_tests PRIVATE m)

    add_executable(np_mod_stim_tests
        tests/np_mod_stim_tests.c
        modules/np_mod_stim.c
        src/np_stim_xcheck.c          # OI-FMEA-09: the driver feeds it
    )
    target_include_directories(np_mod_stim_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_stim_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_stim_tests PRIVATE m)

    # OI-SIMFW-17 / REQ-VNSC-07: the auricular VNS driver's contact confirmation
    # (NP-FW-HUB-001 §8.4). np_mod_vns.c is linked real; the HRV session library,
    # the UHDR logger, the safety SPI and the HAL are doubles.
    add_executable(np_mod_vns_tests
        tests/np_mod_vns_tests.c
        modules/np_mod_vns.c
    )
    target_include_directories(np_mod_vns_tests PRIVATE
        include
        ../hrv_biofeedback/include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_vns_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_vns_tests PRIVATE m)

    # OI-SIMFW-16 / REQ-FWEEG-01: the EEG driver reports a lost stop and keeps its
    # recording flag so the next stop retries (NP-FW-HUB-001 §8.2).  np_mod_eeg.c is
    # linked real; the HAL is a double.
    add_executable(np_mod_eeg_tests
        tests/np_mod_eeg_tests.c
        modules/np_mod_eeg.c
    )
    target_include_directories(np_mod_eeg_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_eeg_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_eeg_tests PRIVATE m)
    # OI-SIMFW-19 / REQ-AUDIO-19, REQ-AUDIO-18: the audio driver's level ceiling and
    # EEG-adaptive mode gate (NP-FW-HUB-001 §8.5). np_mod_audio.c is linked real; the HAL is a double.
    add_executable(np_mod_audio_tests
        tests/np_mod_audio_tests.c
        modules/np_mod_audio.c
    )
    target_include_directories(np_mod_audio_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_audio_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_audio_tests PRIVATE m)
    # OI-SIMFW-21 / REQ-NASAL-15: the intranasal driver leaves nothing emitting when a
    # drive command fails part way (NP-FW-HUB-001 §8.7).  np_mod_intranasal.c is
    # linked real; the safety SPI, the SHDR log and the HAL are doubles.
    add_executable(np_mod_intranasal_tests
        tests/np_mod_intranasal_tests.c
        modules/np_mod_intranasal.c
    )
    target_include_directories(np_mod_intranasal_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_intranasal_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-FWHUB-26 / REQ-FWHUB-21: the goggle Hall edge interrupt, the enable
    # window it can land in, and the telemetry backstop (NP-FW-HUB-001 §8.6).
    add_executable(np_mod_visual_tests
        tests/np_mod_visual_tests.c
        modules/np_mod_visual.c
        src/np_ppx_detect.c
        src/np_ppx_policy.c
    )
    # FreeRTOS headers only, for np_session_runner.h's types: nothing here
    # calls the kernel, so none of it is linked (the POSIX port's config branch,
    # as np_freertos_smoke_tests selects it; gnu11 for the port's prototypes).
    target_include_directories(np_mod_visual_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/portable/ThirdParty/GCC/Posix
    )
    target_compile_definitions(np_mod_visual_tests PRIVATE
        NP_FREERTOS_POSIX_HOST _GNU_SOURCE)
    target_compile_options(np_mod_visual_tests PRIVATE
        -std=gnu11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_visual_tests PRIVATE m)

    # REQ-FWHUB-74: the cervical VNS cardiac cutoff's sensitivity, the hub's half (a Config record and the GATT read/write).
    add_executable(np_cardiac_sens_tests
        tests/np_cardiac_sens_tests.c
        src/np_cardiac_sens.c
    )
    target_include_directories(np_cardiac_sens_tests PRIVATE include ../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_cardiac_sens_tests PRIVATE -Wall -Wextra -std=c11)

    # REQ-FWHUB-100, NP-FW-NVRAM-001 §8.5.1 (OI-NVRAM-24): the working-environment record against a simulated sensor and a
    # one-record store stub.  -DNPTEST_HOST opens the release-gate hook; the gate as built is shut.
    add_executable(np_work_env_tests
        tests/np_work_env_tests.c
        src/np_work_env.c
    )
    target_include_directories(np_work_env_tests PRIVATE include ../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_work_env_tests PRIVATE -Wall -Wextra -std=c11 -DNPTEST_HOST)

    # SWR-SS-09: SESSION_HOLD, why a session is held (the characteristic; the cause is the runner's). Pure C.
    add_executable(np_session_hold_tests
        tests/np_session_hold_tests.c
        src/np_session_hold.c
    )
    target_include_directories(np_session_hold_tests PRIVATE include ../common/include)
    target_compile_options(np_session_hold_tests PRIVATE -Wall -Wextra -std=c11 -DNPTEST_HOST)

    # REQ-FWHUB-71: the detector's two clinician switches (a Config record, the GATT read/write, the asymmetry).
    add_executable(np_ppx_config_tests
        tests/np_ppx_config_tests.c
        src/np_ppx_config.c
        src/np_ppx_detect.c
        src/np_ppx_policy.c
    )
    target_include_directories(np_ppx_config_tests PRIVATE include ../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_ppx_config_tests PRIVATE -Wall -Wextra -std=c11)
    target_link_libraries(np_ppx_config_tests PRIVATE m)

    # REQ-FWHUB-67 / -69 / -70 / -71: the photoparoxysmal detector, its "cannot see" rule and the policy that says what it may replace.
    # Pure C, run against synthetic signals (the harness a validation would use; it is not the validation).
    add_executable(np_ppx_tests
        tests/np_ppx_tests.c
        src/np_ppx_detect.c
        src/np_ppx_policy.c
    )
    target_include_directories(np_ppx_tests PRIVATE include)
    target_compile_options(np_ppx_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_ppx_tests PRIVATE m)

    # REQ-FWHUB-69 / OI-FWHUB-32 (1a): which ADC channel is occipital and which judge a discharge generalised, as a table.
    add_executable(np_ppx_roles_tests
        tests/np_ppx_roles_tests.c
        src/np_ppx_roles.c
        src/np_ppx_detect.c
    )
    target_include_directories(np_ppx_roles_tests PRIVATE include)
    target_compile_options(np_ppx_roles_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_ppx_roles_tests PRIVATE m)

    # OI-FMEA-09 / FMEA-M03-02: the commanded-versus-delivered stimulation
    # cross-check. Pure C; the runner that calls it compiles in np_runner_load_tests, which reaches only the load.
    add_executable(np_stim_xcheck_tests
        tests/np_stim_xcheck_tests.c
        src/np_stim_xcheck.c
    )
    target_include_directories(np_stim_xcheck_tests PRIVATE include)
    target_compile_options(np_stim_xcheck_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_stim_xcheck_tests PRIVATE m)

    # OI-SIMFW-31 / REQ-FWHUB-41: the cross-check's non-finite reading, built with
    # the device's floating-point flags (-O2 -ffast-math -fno-math-errno
    # -ffreestanding, as np_hub_control below) because those flags are what can
    # fold isfinite() away, and a plain test on the float's bits with it (Apple
    # clang).  It also tests np_float_is_finite (common/include/np_float_class.h)
    # directly.  The test source #errors if -ffinite-math-only is lost.
    add_executable(np_stim_xcheck_nonfinite_tests
        tests/np_stim_xcheck_nonfinite_tests.c
        src/np_stim_xcheck.c
    )
    target_include_directories(np_stim_xcheck_nonfinite_tests PRIVATE include)
    target_compile_options(np_stim_xcheck_nonfinite_tests PRIVATE
        -std=c11 -Wall -Wextra -O2 -g -DNPTEST_HOST
        -ffast-math -fno-math-errno -ffreestanding)
    target_link_libraries(np_stim_xcheck_nonfinite_tests PRIVATE m)

    # REQ-FWHUB-11 / -17 / -18: the heartbeat's session_status byte, the mask it
    # transmits, and the session-signature command frame. Links the real
    # np_safety_spi.c; the kernel is not linked (its two critical-section calls
    # are doubles in the test), so the POSIX port's headers are enough.
    add_executable(np_safety_spi_tests
        tests/np_safety_spi_tests.c
        src/np_safety_spi.c
    )
    target_include_directories(np_safety_spi_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/kernel/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/freertos/portable/ThirdParty/GCC/Posix
    )
    target_compile_definitions(np_safety_spi_tests PRIVATE
        NP_FREERTOS_POSIX_HOST _GNU_SOURCE)
    target_compile_options(np_safety_spi_tests PRIVATE
        -std=gnu11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # OI-LOG-01..04: session-log eMMC backing (block-coalescing append writer).
    add_executable(np_log_backend_tests
        tests/np_log_backend_tests.c
        src/np_log_backend.c
        # OI-LFS-11: the session logger opens and closes the per-session UHDR
        # files, so its session boundaries are tested here, over the same
        # host model of the lower HAL.
        src/np_session_log.c
        tests/np_port_auth_double.c   # REQ-FWHUB-142: np_log_shdr_zone_auth() notes the verdict (no Config store here)
        tests/np_fault_state_double.c # REQ-FWHUB-151: the logger notes each fault it writes (no Config store here)
        src/np_adaptation_log.c
        # REQ-FWHUB-122 (a): the ID the logger keeps for a session whose file
        # failed reaches the cervical fault summary, both real.  The summary
        # links the transport and the upload challenge, as in its own test.
        src/np_cvns_fault_summary.c
        src/np_transport.c
        src/np_upload_challenge.c
    )
    target_include_directories(np_log_backend_tests PRIVATE
        include
        ${NP_BOOTLOADER_INCLUDE_DIR}   # np_config.h: partition sizes
        ../hrv_biofeedback/include     # np_log_hrv.h: the HRV session record (OI-HRV-03)
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include   # np_cvns_types.h, np_cvns_config.h
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
    )
    target_compile_options(np_log_backend_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    # REQ-SW03-80 (a), OI-NVRAM-29: the session file the app's reader walks, held to one layout with it.
    target_compile_definitions(np_log_backend_tests PRIVATE
        NP_SESSION_FILE_GOLDEN_JSON="${CMAKE_CURRENT_SOURCE_DIR}/../../common/testdata/session-file-golden.json")

    # OI-LFS-01: the vendored littlefs SOUP record, NeurOne's build-time
    # configuration of it, and the EMMC-FS-01 Config instance + mount-time
    # validator.  Links np_littlefs (so the pinned bytes are compile-checked
    # under NeurOne's configuration) and np_crypto (so the VERSION record's
    # per-file SHA-256 is recomputed rather than trusted).
    add_executable(np_lfs_config_tests
        tests/np_lfs_config_tests.c
        src/np_lfs_instance.c
    )
    target_include_directories(np_lfs_config_tests PRIVATE include)
    target_link_libraries(np_lfs_config_tests PRIVATE np_littlefs np_crypto)
    target_compile_definitions(np_lfs_config_tests PRIVATE
        NPTEST_HOST
        NP_LITTLEFS_DIR_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../vendor/littlefs")
    target_compile_options(np_lfs_config_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # OI-LFS-02: the NeurOne power-loss injection test against claims L-1…L-4.
    # Mounts the EMMC-FS-01 instance over np_lfs_powerbd.c — NeurOne's own
    # injecting block device, written rather than vendored because upstream's
    # bd/lfs_emubd.* is deliberately not in the tree (NP-SOUP-LFS-001 §7.5) —
    # and sweeps a power cut across every medium-touching op of each commit
    # sequence, under three tear models.  Links np_crypto so the record checker
    # is np_crc32 rather than the component's own lfs_crc.
    add_executable(np_lfs_powerloss_tests
        tests/np_lfs_powerloss_tests.c
        tests/np_lfs_powerbd.c
        src/np_lfs_instance.c
    )
    target_include_directories(np_lfs_powerloss_tests PRIVATE include tests)
    target_link_libraries(np_lfs_powerloss_tests PRIVATE np_littlefs np_crypto)
    target_compile_definitions(np_lfs_powerloss_tests PRIVATE NPTEST_HOST)
    target_compile_options(np_lfs_powerloss_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # NP-SOUP-LFS-001 Rev 4 §13 (OI-LFS-06/-08/-09): the Config store — the
    # caller rules §11 found the applicable anomalies depend on.  Reproduces
    # upstream #1205 through raw littlefs and shows it not reaching a store
    # caller; sweeps the store's own orderings (in-place O_TRUNC replace and
    # two-copy write; the journal append went with the journal, OI-NVRAM-21)
    # under a power cut at every op.
    add_executable(np_cfg_store_tests
        tests/np_cfg_store_tests.c
        tests/np_lfs_powerbd.c
        tests/np_lfs_sweep.c
        src/np_cfg_store.c
        src/np_session_count.c        # OI-LFS-12: the persisted session count
        src/np_reset_marker.c         # OI-NVRAM-05: the durable factory-reset marker
        src/np_pairing_table.c        # REQ-FWHUB-96 (c): the pairing table after a factory reset's R-7 and R-10
        src/np_hexmap_nvram.c         # OI-HEXMAP-01: npmp.bin through the store
        src/np_module_map.c           # OI-HEXMAP-01: persist/restore end to end
        src/np_lfs_instance.c
    )
    target_include_directories(np_cfg_store_tests PRIVATE include tests
        ${CMAKE_CURRENT_SOURCE_DIR}/../factory_reset/include)
    target_link_libraries(np_cfg_store_tests PRIVATE np_littlefs np_crypto)
    target_compile_definitions(np_cfg_store_tests PRIVATE NPTEST_HOST)
    target_compile_options(np_cfg_store_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # NP-SOUP-LFS-001 Rev 4 §13.1 (OI-LFS-05): the UHDR and SHDR instances.
    # Mounts the REAL geometry (1,767,168 / 131,072 blocks) over a sparse
    # medium and sweeps L-1/L-2 on it; carries the evidence for ECR-EMMC-002
    # (prog_size below the 512-byte XTS unit loses committed data under a
    # read-modify-write tear — for the logs as EMMC-FS-01 Rev 2 printed them, and for
    # the Config geometry at 256, which moved the Config instance to 512 —
    # OI-LFS-10); and measures the specified
    # lookahead's allocator traversals in reads.
    add_executable(np_lfs_log_instance_tests
        tests/np_lfs_log_instance_tests.c
        tests/np_lfs_powerbd.c
        tests/np_lfs_sweep.c
        src/np_lfs_log_instance.c
        src/np_lfs_instance.c
        src/np_cfg_store.c
    )
    target_include_directories(np_lfs_log_instance_tests PRIVATE
        include tests ${NP_BOOTLOADER_INCLUDE_DIR})
    target_link_libraries(np_lfs_log_instance_tests PRIVATE np_littlefs np_crypto)
    target_compile_definitions(np_lfs_log_instance_tests PRIVATE NPTEST_HOST)
    target_compile_options(np_lfs_log_instance_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # OI-HUB-MAIN-01: protocol transport reassembly + single-slot mailbox.
    add_executable(np_transport_tests
        tests/np_transport_tests.c
        src/np_transport.c
        src/np_upload_challenge.c     # REQ-FWHUB-97: the take consumes the upload challenge
    )
    target_include_directories(np_transport_tests PRIVATE include)
    target_compile_options(np_transport_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # NP-SW-FAULTMSG-001 §9.6: cervical offline-fault summary (CVNS_FAULT_STATUS
    # frame, per-user scope, persisted blob, ATT write handlers).  Links
    # np_transport.c for its host-modeled critical section.
    add_executable(np_cvns_fault_summary_tests
        tests/np_cvns_fault_summary_tests.c
        src/np_cvns_fault_summary.c
        src/np_transport.c
        src/np_upload_challenge.c     # REQ-FWHUB-97: np_transport.c consumes the upload challenge at the take
    )
    target_include_directories(np_cvns_fault_summary_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
    )
    target_compile_options(np_cvns_fault_summary_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_cvns_fault_summary_tests m)

    # OI-WA-03 / GitHub #381: the BLE GATT server table, its read/write/notify
    # dispatch, and the warranty token it serves.  Links the real cervical
    # fault summary so the 0x0014/0x0015/0x0016 rows are tested end to end.
    # np_cfg_store.h is included for its API only (the replicated-record calls
    # are modelled in the test); it pulls in lfs.h, hence the littlefs headers.
    add_executable(np_gatt_server_tests
        tests/np_gatt_server_tests.c
        src/np_gatt_server.c
        src/np_char_window.c          # REQ-FWHUB-99 (the GATT table references it)
        ../shdr/src/np_accel_char_window.c   # np_accel_char_window_ended, the decision it reports
        src/np_upload_check.c         # SWR-UP-01
        src/np_session_stop.c         # SWR-SS-06
        src/np_session_progress.c     # SWR-SS-07
        src/np_session_hold.c         # SWR-SS-09
        src/np_warranty_token.c
        src/np_consumables.c
        src/np_pause_limit.c          # SWR-SS-05
        src/np_status_led.c           # REQ-FWHUB-86 (the GATT table references it)
        src/np_ppx_config.c           # REQ-FWHUB-71 (the GATT table references it)
        src/np_cardiac_sens.c         # REQ-FWHUB-74 (the GATT table references it)
        src/np_ppx_detect.c
        src/np_ppx_policy.c
        src/np_cvns_fault_summary.c
        src/np_transport.c
        src/np_upload_challenge.c     # REQ-FWHUB-97 (the GATT table serves it)
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_export_receipts.c  # REQ-FWHUB-102 (k): cleared at disconnect
        src/np_profile_open.c         # REQ-FWHUB-139 (e): closed at disconnect
        src/np_prediction_store.c     # REQ-FWHUB-150 (the GATT table serves it)
    )
    target_include_directories(np_gatt_server_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/include  # np_uhdr_export.h (REQ-FWHUB-102 (k))
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}  # np_sw02_platform_hal.h (OI-AND-WIRE-02: the serial seam)
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>
    )
    target_compile_options(np_gatt_server_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_gatt_server_tests PRIVATE np_crypto m)

    # OI-ACC-08 (#381): the CONSUMABLE_STATUS producer — increment rule,
    # replacement reset, persistence (never zero over an unreadable record,
    # never an older snapshot over a newer one) and change-only notification.
    # Links the real GATT server so the wire bytes are read through 0x0007.
    add_executable(np_consumables_tests
        tests/np_consumables_tests.c
        src/np_consumables.c
        src/np_char_window.c          # REQ-FWHUB-99 (the GATT table references it)
        ../shdr/src/np_accel_char_window.c
        src/np_pause_limit.c          # SWR-SS-05 (the GATT table references it)
        src/np_status_led.c           # REQ-FWHUB-86 (the GATT table references it)
        src/np_ppx_config.c
        src/np_cardiac_sens.c
        src/np_ppx_detect.c
        src/np_ppx_policy.c
        src/np_gatt_server.c
        src/np_upload_check.c
        src/np_session_stop.c
        src/np_session_progress.c
        src/np_session_hold.c
        src/np_warranty_token.c
        src/np_cvns_fault_summary.c
        src/np_transport.c
        src/np_upload_challenge.c     # REQ-FWHUB-97 (the GATT table serves it)
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_export_receipts.c  # REQ-FWHUB-102 (k): cleared at disconnect
        src/np_profile_open.c         # REQ-FWHUB-139 (e): closed at disconnect
        src/np_prediction_store.c     # REQ-FWHUB-150 (the GATT table serves it)
    )
    target_include_directories(np_consumables_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/include  # np_uhdr_export.h (REQ-FWHUB-102 (k))
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}  # np_gatt_server.c includes np_sw02_platform_hal.h (OI-AND-WIRE-02)
        ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>
    )
    target_compile_options(np_consumables_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_consumables_tests PRIVATE np_crypto m)

    # REQ-FWHUB-94, -95, -96 (NP-FW-HUB-001 §2.6, OI-SIMFW-71): the secure channel's pairing table —
    # capacity, one admin, re-pairing, who may remove whom, the admin-key lookup, and fail-closed
    # loading and writing.  The Config store is an in-memory replicated record that can be made
    # absent, unreadable or refusing (np_cfg_store_tests runs the table through the real store and a
    # zeroed partition, for the factory reset).
    add_executable(np_pairing_table_tests
        tests/np_pairing_table_tests.c
        src/np_pairing_table.c
    )
    target_include_directories(np_pairing_table_tests PRIVATE
        include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/tests     # np_ed25519_small_order_vectors.h (REQ-FWHUB-94 (f), -96 (d))
    )
    target_compile_options(np_pairing_table_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    # np_pairing_table.c asks np_crypto whether an admin signing key is of small order (np_ed25519_pubkey_is_small_order).
    target_link_libraries(np_pairing_table_tests PRIVATE np_crypto)

    # REQ-FWHUB-103 (NP-FW-HUB-001 §2.6): the physical pairing reset — a hold of the rear toggle that clears
    # the pairing table and nothing else.  Real: the hold detector and the pairing table.  Doubles: the
    # toggle (a scripted reader) and the Config store (an in-memory record that counts writes to any other).
    add_executable(np_pairing_reset_tests
        tests/np_pairing_reset_tests.c
        src/np_pairing_reset.c
        src/np_pairing_table.c
    )
    target_include_directories(np_pairing_reset_tests PRIVATE
        include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>
    )
    target_compile_options(np_pairing_reset_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_pairing_reset_tests PRIVATE np_crypto)   # np_pairing_table.c: the small-order check

    # REQ-FWHUB-102, REQ-FWHUB-101 (c) (NP-FW-HUB-001 §4.7, OI-PRIV-27): the factory-reset command's verifier, dispatch rule,
    # transport record and hand-off to the wipe, against the shared Rust core's golden blobs.  Real: the verifier, the
    # serial rule, the Ed25519 check (np_crypto's vendored Monocypher), the lease, the upload check, the mailbox and its
    # challenge, the receipt table.  Doubles: the admin-key lookup, the profile list, np_factory_reset_execute, the HAL seams.
    add_executable(np_reset_cmd_tests
        tests/np_reset_cmd_tests.c
        src/np_reset_cmd.c
        src/np_protocol.c
        src/np_proto_verify.c
        src/np_session_lease.c
        src/np_upload_check.c
        src/np_transport.c
        src/np_upload_challenge.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_export_receipts.c
    )
    target_include_directories(np_reset_cmd_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../factory_reset/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/tests     # np_ed25519_small_order_vectors.h (REQ-FWHUB-76 (b), -102 (o))
    )
    target_compile_definitions(np_reset_cmd_tests PRIVATE
        NP_RESET_GOLDEN_JSON="${CMAKE_CURRENT_SOURCE_DIR}/../../common/testdata/reset-blob-golden.json")
    target_compile_options(np_reset_cmd_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_reset_cmd_tests PRIVATE np_crypto)

    # REQ-FWHUB-139 (NP-FW-HUB-001 §4.9, OI-PRIV-34 of NP-PRIV-ANALYSIS-004): the profile-unlock command, its verifier,
    # the open profile and its link rule.  Real: the command, the open profile, the profile store and its unlock over
    # their own NPTEST_HOST models (np_uhdr_profile.c, np_uhdr_key.c: models, not cryptography), the serial rule, the
    # lease, the upload check, the mailbox and its challenge, and the reset verifier (cross-kind refusals).
    # Doubles: the serial and protocol-key seams, the GATT notify, and the seams only the other verifiers reach.
    add_executable(np_profile_cmd_tests
        tests/np_profile_cmd_tests.c
        src/np_profile_cmd.c
        src/np_profile_open.c
        src/np_reset_cmd.c
        src/np_warranty_token.c
        src/np_protocol.c
        src/np_proto_verify.c
        src/np_session_lease.c
        src/np_upload_check.c
        src/np_transport.c
        src/np_upload_challenge.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_profile.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_key.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/src/np_uhdr_export_receipts.c
    )
    target_include_directories(np_profile_cmd_tests PRIVATE
        include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}/../factory_reset/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher
    )
    target_include_directories(np_profile_cmd_tests PRIVATE
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>   # np_cfg_store.h names lfs.h; nothing is linked
    )
    target_compile_definitions(np_profile_cmd_tests PRIVATE
        NP_PROFILE_GOLDEN_JSON="${CMAKE_CURRENT_SOURCE_DIR}/../../common/testdata/profile-blob-golden.json")
    target_compile_options(np_profile_cmd_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_profile_cmd_tests PRIVATE np_crypto)

    # REQ-FWHUB-93: the per-module running totals (Map 3, NP-FW-NVRAM-001 §8.5) —
    # presence and use with their time, faults per code, mates, dose, throttles,
    # the flags, the upserted record, never over an unreadable one, and the
    # record's version rule (§7.2), which np_map3_record_tests checked for the
    # retired journal.
    add_executable(np_module_usage_tests
        tests/np_module_usage_tests.c
        src/np_module_usage.c
    )
    target_include_directories(np_module_usage_tests PRIVATE
        include
        ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>
    )
    target_compile_options(np_module_usage_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-98: the general-SHDR content gate (NP-FW-NVRAM-001 D-39, D-42;
    # REQ-SHDR-12 (d)) — which fields an SHDR record may carry for the owner's
    # agreed content level and the characterisation window.
    add_executable(np_shdr_content_tests
        tests/np_shdr_content_tests.c
        src/np_shdr_content.c
    )
    target_include_directories(np_shdr_content_tests PRIVATE include)
    target_compile_options(np_shdr_content_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-125, -126, -127 (NP-FW-HUB-001 §6.12, OI-FLEET-02): the SHDR fleet record's writer — the header,
    # sections, rows and fields, the value encodings, the refusals, and the golden records the fleet ingest's tests
    # read (common/testdata/shdr-record-golden.json; NP_SHDR_REGEN_GOLDEN=1 rewrites it).  Real: the encoder and the
    # builder, and np_shdr_seq_store.c (REQ-FWHUB-140).  Doubles: np_log_session_count(), np_cons_read() and the
    # Config store's replicated record, so no store is linked.
    add_executable(np_shdr_record_tests
        tests/np_shdr_record_tests.c
        src/np_shdr_record.c
        src/np_shdr_seq_store.c       # REQ-FWHUB-140, over a double of the Config store's replicated record
        src/np_module_ref.c           # REQ-FWHUB-141, with the host build of common/npps-boot below
        src/np_port_auth.c            # REQ-FWHUB-142, over the same Config double
        src/np_modref_book.c          # REQ-FWHUB-143, over the same Config double
        src/np_fault_state.c          # REQ-FWHUB-151, over the same Config double
        src/np_storage_health.c       # REQ-FWHUB-153, over a double of the platform's read
        src/np_shdr_inventory.c       # REQ-FWHUB-154, over the real module map
        src/np_module_map.c
        src/np_socket_layouts.generated.c   # the layouts NP_SHDR_MODULE_ROWS_MAX is held to
    )
    # REQ-FWHUB-141: np_module_ref_derive() is common/npps-boot's (CLAUDE.md §22).  The host build of the crate the
    # bootloader's host tests already link (target np_bootloader_npps_boot_host, firmware/bootloader/CMakeLists.txt).
    add_dependencies(np_shdr_record_tests np_bootloader_npps_boot_host)
    target_link_libraries(np_shdr_record_tests PRIVATE np_crypto)
    target_link_libraries(np_shdr_record_tests PRIVATE
        ${CMAKE_BINARY_DIR}/bootloader/npps-boot-host/bootloader/libneurone_npps_boot.a ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_shdr_record_tests PRIVATE pthread m)
    endif()
    target_include_directories(np_shdr_record_tests PRIVATE include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(np_shdr_record_tests PRIVATE
        NP_SHDR_GOLDEN_JSON="${CMAKE_CURRENT_SOURCE_DIR}/../../common/testdata/shdr-record-golden.json")
    target_compile_options(np_shdr_record_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-145, REQ-FWHUB-146 (NP-FW-HUB-001 §6.13 (c), (d); OI-PRIV-119): the transfer secret's prepare, commit
    # and discard, and the hand-over a commit over an earlier secret owes.  Real: the module, the module book, module_ref
    # and the warranty token, with the host build of common/npps-boot (np_transfer_digest, np_module_ref_derive).
    # Doubles: the store outside Config (OI-PRIV-127), the Config store's replicated record, the TRNG.
    add_executable(np_transfer_secret_tests
        tests/np_transfer_secret_tests.c
        src/np_transfer_secret.c
        src/np_modref_book.c
        src/np_module_ref.c
        src/np_warranty_token.c
    )
    add_dependencies(np_transfer_secret_tests np_bootloader_npps_boot_host)
    target_link_libraries(np_transfer_secret_tests PRIVATE
        ${CMAKE_BINARY_DIR}/bootloader/npps-boot-host/bootloader/libneurone_npps_boot.a ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_transfer_secret_tests PRIVATE pthread m)
    endif()
    target_include_directories(np_transfer_secret_tests PRIVATE include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_transfer_secret_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-148 (NP-FW-NVRAM-001 §3.6; OI-PRIV-127): the store a factory reset leaves alone, and the transfer secret
    # over it.  Real: the store and np_transfer_secret.c, with the host build of common/npps-boot (np_transfer_digest).
    # Doubles: the medium, the seal, the TRNG, the module book and the warranty token.
    add_executable(np_retained_store_tests
        tests/np_retained_store_tests.c
        src/np_retained_store.c
        src/np_transfer_secret.c
    )
    add_dependencies(np_retained_store_tests np_bootloader_npps_boot_host)
    target_link_libraries(np_retained_store_tests PRIVATE
        ${CMAKE_BINARY_DIR}/bootloader/npps-boot-host/bootloader/libneurone_npps_boot.a ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_retained_store_tests PRIVATE pthread m)
    endif()
    target_include_directories(np_retained_store_tests PRIVATE include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_retained_store_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-149, REQ-FWHUB-145 (f), REQ-FWHUB-155 (OI-PRIV-127): the retained store on the card, under its seal, and a
    # factory reset's own eMMC steps run past it.  The two platform files are named one by one: np_platform itself is
    # traps, and links into no host test.
    add_executable(np_retained_driver_tests
        tests/np_retained_driver_tests.c
        src/np_retained_store.c
        src/np_transfer_secret.c
        ../platform/src/np_platform_retained.c
        ../platform/src/np_platform_emmc.c
    )
    add_dependencies(np_retained_driver_tests np_bootloader_npps_boot_host)
    target_link_libraries(np_retained_driver_tests PRIVATE
        ${CMAKE_BINARY_DIR}/bootloader/npps-boot-host/bootloader/libneurone_npps_boot.a ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_retained_driver_tests PRIVATE pthread m)
    endif()
    target_include_directories(np_retained_driver_tests PRIVATE include ../factory_reset/include
        ${NP_BOOTLOADER_INCLUDE_DIR} $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_options(np_retained_driver_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # REQ-FWHUB-150 (NP-FW-HUB-001 §6.14; OI-PRIV-126): the fleet's predicted faults on the helmet — the list's rules
    # against the lists common/npps-core wrote and refuses (common/testdata/predictions-golden.json), who may replace the
    # set, a failed write, a reboot, a reset and a boot refused SHDR, the pages, and each module resolved through the
    # real module book, module map and common/npps-boot.  Doubles: the SHDR file, the Config store's replicated record,
    # the TRNG and the module map's file.  The characteristic itself (its link and lengths) is np_gatt_server_tests'.
    add_executable(np_prediction_store_tests
        tests/np_prediction_store_tests.c
        src/np_prediction_store.c
        src/np_prediction_resolve.c
        src/np_modref_book.c
        src/np_module_ref.c
        src/np_module_map.c
    )
    add_dependencies(np_prediction_store_tests np_bootloader_npps_boot_host)
    target_link_libraries(np_prediction_store_tests PRIVATE
        ${CMAKE_BINARY_DIR}/bootloader/npps-boot-host/bootloader/libneurone_npps_boot.a ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_prediction_store_tests PRIVATE pthread m)
    endif()
    target_include_directories(np_prediction_store_tests PRIVATE include
        $<TARGET_PROPERTY:np_littlefs,INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(np_prediction_store_tests PRIVATE
        NP_PREDICTIONS_GOLDEN_JSON="${CMAKE_CURRENT_SOURCE_DIR}/../../common/testdata/predictions-golden.json")
    target_compile_options(np_prediction_store_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)

    # Hub ↔ cervical VNS library integration + cardiac-interlock config.
    # Links the real np_cervical_vns library sources directly (host build).
    set(NP_CVNS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../cervical_vns)
    add_executable(np_mod_cvns_tests
        tests/np_mod_cvns_tests.c
        modules/np_mod_cvns.c
        ${NP_CVNS_DIR}/src/np_cvns_session.c
        ${NP_CVNS_DIR}/src/np_cvns_stim.c
        ${NP_CVNS_DIR}/src/np_cvns_interlock.c
    )
    target_include_directories(np_mod_cvns_tests PRIVATE
        include
        ${NP_CVNS_DIR}/include
        ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}
    )
    target_compile_options(np_mod_cvns_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNPTEST_HOST)
    target_link_libraries(np_mod_cvns_tests m)

    return()
endif()

# ── Toolchain guard ────────────────────────────────────────────────────────────
if(NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "This project requires the ARM cross-compiler toolchain.\n"
        "Pass -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm-none-eabi.cmake")
endif()

# ── Sources ────────────────────────────────────────────────────────────────────
set(HUB_SOURCES
    src/np_hub_control_main.c
    src/np_module_registry.c
    src/np_protocol.c
    src/np_session_runner.c
    src/np_image_floor.c          # REQ-SW02-24 (g): no session on an image below the rollback floor
    src/np_image_floor_handoff.c  # REQ-SW02-24 (g): the bootloader's hand-over block (device only)
    src/np_session_lease.c
    src/np_session_log.c
    src/np_port_auth.c            # REQ-FWHUB-142: each accessory slot's latest authentication verdict
    src/np_fault_state.c          # REQ-FWHUB-151: the helmet's faults as latest state
    src/np_storage_health.c       # REQ-FWHUB-153: the eMMC's own wear verdicts
    src/np_log_backend.c          # OI-LOG-01..04: session-log eMMC backing
    src/np_transport.c            # OI-HUB-MAIN-01: BLE/USB-C protocol transport
    src/np_upload_challenge.c     # REQ-FWHUB-97: the one-time upload challenge (OI-PRIV-31)
    src/np_reset_cmd.c            # REQ-FWHUB-102, REQ-FWHUB-101: the factory-reset command (OI-PRIV-27)
    src/np_profile_cmd.c          # REQ-FWHUB-139: the profile-unlock command (OI-PRIV-34, NP-PRIV-ANALYSIS-004)
    src/np_profile_open.c         # REQ-FWHUB-139 (d) to (f): the open profile
    src/np_adaptation_log.c
    src/np_safety_spi.c
    src/np_cvns_reenable.c        # OI-CVNS-HUB-01: CVNS re-enable manager
    src/np_cvns_fault_summary.c   # NP-SW-FAULTMSG-001 §9.6: offline-fault summary + GATT handlers
    src/np_gatt_server.c          # OI-WA-03 / #381: BLE GATT service table + dispatch
    src/np_proto_verify.c         # OI-SIMFW-42: the protocol signature check (Ed25519 over a blob, not capped at 256 bytes)
    src/np_upload_check.c         # SWR-UP-01: hash of the received protocol + verdict, UPLOAD_CHECK
    src/np_session_stop.c         # SWR-SS-06: SESSION_STOP write ends the session
    src/np_session_progress.c     # SWR-SS-07: SESSION_PROGRESS frame
    src/np_session_fitting.c      # SWR-HV-02: hardware fitted at session start
    src/np_session_pause.c        # SWR-SS-05: paused session clock + slot tracker
    src/np_warranty_token.c       # OI-WA-03: NP-FW-EMMC-002 §A warranty token
    src/np_transfer_secret.c      # REQ-FWHUB-145, -146, -155: the transfer secret (its commands are not built)
    src/np_retained_store.c       # REQ-FWHUB-148: the store a factory reset leaves alone (OI-PRIV-127)
    src/np_modref_book.c          # REQ-FWHUB-143: the module book the hand-over empties (nothing fills it yet)
    src/np_module_ref.c           # REQ-FWHUB-141: what the book keys on
    src/np_consumables.c          # OI-ACC-08: CONSUMABLE_STATUS session counts
    src/np_module_usage.c         # REQ-FWHUB-93: per-module running totals
    src/np_shdr_content.c         # REQ-FWHUB-98: the general-SHDR content gate (no state)
    src/np_shdr_record.c          # REQ-FWHUB-125..127: the SHDR fleet record's wire format (OI-FLEET-02; nothing calls it yet)
    src/np_shdr_seq_store.c       # REQ-FWHUB-140: the record's upload order kept in Config (nothing calls it yet)
    src/np_prediction_store.c     # REQ-FWHUB-150: the fleet's predicted faults (OI-PRIV-126)
    src/np_prediction_resolve.c   # REQ-FWHUB-150 (e): which module a predicted fault names
    src/np_pause_limit.c          # SWR-SS-05: the owner's pause time limit
    src/np_pairing_table.c        # REQ-FWHUB-94..96: the OI-SIMFW-71 pairing table (the table only; no channel)
    src/np_pairing_reset.c        # REQ-FWHUB-103: the physical pairing reset (a long hold of the rear toggle)
    src/np_status_led.c           # REQ-FWHUB-85/-85: the status indicators and stealth mode (OI-PRIV-37)
    src/np_char_window.c          # REQ-FWHUB-99: CHAR_WINDOW, whether the characterisation window has ended (OI-NVRAM-26)
    src/np_ppx_config.c           # REQ-FWHUB-71: the detector's clinician switches
    src/np_cardiac_sens.c         # REQ-FWHUB-74: the cervical cutoff's sensitivity
    src/np_work_env.c             # REQ-FWHUB-100: the working-environment record (gate shut, OI-NVRAM-24 (f))
    src/np_session_hold.c         # SWR-SS-09: why a session is held
    src/np_ramp_plan.c            # SWR-SS-05: coordinated ramp-up
    src/np_module_map.c           # Hex zone-module addressing + NVRAM map (redesign study)
    src/np_socket_layouts.c       # REQ-FWHUB-64: socket table by hardware version (lookup)
    src/np_layout_bind.c          # REQ-FWHUB-64: bind the helmet's layout at bring-up; session admission
    src/np_socket_layouts.generated.c  # generated by scripts/sync-socket-map.ts from hardware/np_socket_map*.json
    src/np_hexmap_nvram.c         # OI-HEXMAP-01: npmp.bin on Config through np_cfg_store
    src/np_hexmap_inventory.c     # OI-HEXMAP-02: tile UID + element inventory over the socket seam
    src/np_lfs_instance.c         # OI-LFS-01: EMMC-FS-01 littlefs instance + mount validator
    src/np_cfg_store.c            # OI-LFS-06/-08/-09: Config store — the littlefs caller rules
    src/np_reset_marker.c         # OI-NVRAM-05: durable factory-reset marker in Config
    src/np_lfs_log_instance.c     # OI-LFS-05: UHDR/SHDR littlefs instances + mount validator
    src/np_session_count.c        # OI-LFS-12: device session count persisted in Config
    src/np_pbm_cal_bridge.c       # OI-HUB-C06: UID-keyed calibration -> pbm seams
    src/np_pbm_socket_telem.c     # OI-FWHUB-10: socket dose metering + tile health
    src/np_socket_dispatch.c      # OI-FWHUB-01: socket-indexed dispatch registry
    src/np_chan_decl.c            # OI-MMSOCK-02: electrode-geometry declarations to the safety MCU
    src/np_stim_xcheck.c          # OI-FMEA-09: commanded-vs-delivered stimulation cross-check
    src/np_ppx_detect.c           # REQ-FWHUB-67/-69: the photoparoxysmal detector (not armed: evidence NONE)
    src/np_ppx_policy.c           # REQ-FWHUB-70/-71: what the detector may replace
    src/np_pbm_power_gov.c        # OI-FWHUB-09 / OI-HEXTILE-09: governor, CLOSED by default
    src/np_hub_freertos_hooks.c   # FreeRTOS app hooks (stack overflow, malloc, assert)

    modules/np_mod_pbm.c
    modules/np_mod_eeg.c
    modules/np_mod_stim.c
    modules/np_mod_vns.c
    modules/np_mod_audio.c
    modules/np_mod_visual.c
    modules/np_mod_intranasal.c
    modules/np_mod_cvns.c         # hub ↔ np_cervical_vns integration + cardiac interlock
    modules/np_mod_t2_stubs.c     # T2 + accessory detect/init/control stubs
)

add_library(np_hub_control STATIC ${HUB_SOURCES})

target_include_directories(np_hub_control
    PUBLIC  include
    PRIVATE ${NP_PLATFORM_INCLUDE_DIRS}
            ${NP_SW02_PLATFORM_HAL_INCLUDE_DIRS}  # np_sw02_platform_hal.h (OI-SWCI-40)
            ${NP_BOOTLOADER_INCLUDE_DIR}   # np_config.h: partition sizes (np_log_backend.c)
            ${CMAKE_CURRENT_SOURCE_DIR}/../factory_reset/include  # np_reset_marker.c: the HAL it implements
            ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher  # np_proto_verify.c: crypto_ed25519_check (the SOUP np_crypto links)
            ${CMAKE_CURRENT_SOURCE_DIR}/../uhdr_key/include  # np_uhdr_export.h: the profile list and export receipts (REQ-FWHUB-102)
            ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/include    # np_crypto.h, via np_uhdr_export.h
)

# ── Compiler flags ─────────────────────────────────────────────────────────────
target_compile_options(np_hub_control PRIVATE
    ${NP_MAIN_CPU_FLAGS}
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
    -ffast-math
    -fno-math-errno
    -fstack-usage
)

# ── Dependencies ───────────────────────────────────────────────────────────────
# np_hub_control depends on the other firmware libraries for existing module
# infrastructure, and on the vendored FreeRTOS kernel (np_freertos) for the RTOS
# and its headers.  The platform layer is provided by the parent application
# target (clock init, pin mux, peripheral drivers).
target_link_libraries(np_hub_control
    PUBLIC
        np_freertos
        np_littlefs
        np_pbm
        np_hrv_biofeedback
        np_zone_announce
        np_cervical_vns
        m
)
# np_upload_check.c hashes the received protocol bytes (SWR-UP-01) with np_sha256, so the library needs np_crypto's header;
# the application target already links np_crypto, so no second copy is linked.
target_link_libraries(np_hub_control PRIVATE np_crypto)
