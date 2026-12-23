# NeurOne Bootloader — CMake Build
# Target: ST STM32N657 (Cortex-M55), Secure state
# Document: NP-FW-EMMC-001 Rev 1 §8; NP-SW-CI-001 §4.18
#
# NOT RUNNABLE YET: the drivers it needs have stand-ins that refuse
# (NP-SW-CI-001 §4.18.4), and the image carries no header for the boot ROM.
#
# Prerequisites:
#   - ARM GNU Toolchain (arm-none-eabi-gcc ≥ 12.3)
#   - CMake ≥ 3.20
#   - Rust (cargo) with the thumbv8m.main-none-eabihf target, for the RPMB MAC
#     (common/npps-boot, OI-SW02-01): rustup target add thumbv8m.main-none-eabihf
#
# Usage:
#   cmake -B build -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake
#   cmake --build build
#
# The build produces:
#   np_bootloader.elf   — ELF with debug info
#   np_bootloader.bin   — raw binary, without the 1 KiB header the boot ROM needs in
#                         front of it (ST's signing tool writes that)
#   np_bootloader.hex   — Intel HEX (alternative flash format)
#
# Key-injection:
#   The placeholder public key in np_signature.c MUST be replaced before
#   any production firmware is signed.  The secure build step is:
#     1. Build bootloader with PLACEHOLDER key → test build
#     2. Inject production key via objcopy patch at secure build host
#     3. Sign all firmware images with the corresponding private key
#
# Safety MCU firmware is NOT managed by this CMakeLists.  It uses a
# separate STM32CubeMX-generated project in firmware/safety_mcu/.

cmake_minimum_required(VERSION 3.20)

project(np_bootloader C ASM)

# ── Toolchain guard ────────────────────────────────────────────────────────
# Only the bootloader IMAGE requires the cross-compiler.  Since NP-SW-CI-001
# phase 1 this file also carries a host-native test target for the freestanding
# memory primitives (below, under NP_BUILD_TESTS), which builds with the host
# compiler and no ARM toolchain at all — the same shape every other module in
# firmware/ uses.
if(NOT NP_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR
        "This project requires the ARM cross-compiler toolchain.\n"
        "Pass -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-none-eabi.cmake")
endif()

# ── Sources ────────────────────────────────────────────────────────────────
set(BOOTLOADER_SOURCES
    src/np_boot_startup.c  # vector table and entry (NP-SW-CI-001 §4.18)
    src/np_main.c
    src/np_boot_supply.c   # the core supply, before any clock change (OI-FWHUB-58)
    src/np_boot_selector.c # the OTA trial and the running bank (NP-SW-CI-001 §4.19)
    src/np_warm_store.c    # the words that survive a warm reset (NP-SW-CI-001 §4.19)
    src/np_handover.c      # the jump to the application (NP-SW-CI-001 §4.18)
    src/np_signature.c
    src/np_ota.c        # OTA, application side: never reads or raises the floor (REQ-SW02-15 (d))
    src/np_ota_boot.c   # OTA, bootloader side: every floor read and raise (OI-PRIV-32)
    src/np_boot_handoff.c  # the advisory floor handed to the application (REQ-SW02-15 (e))
    ../platform/src/np_emmc_sdmmc.c  # the eMMC (§4.20): fails until the board declares it
    src/np_mem.c        # freestanding memcpy/memset (NP-SW-CI-001 §4.2)
    src/np_app_image.c  # staging limits from the linker (NP-SW-CI-001 §4.3)
    src/np_rollback.c   # anti-rollback floor check (REQ-SW02-15, OI-PRIV-32)
    src/np_rpmb.c       # eMMC RPMB frame protocol (REQ-SW02-16, OI-PRIV-32)
    src/np_rollback_store_rpmb.c  # the floor in the RPMB (REQ-SW02-15, -16)
    ../platform/src/np_trng_n657.c  # the random number driver (REQ-SW02-20)
    src/np_entropy_trng.c         # the RPMB nonce from it (OI-SW02-03)
    # Stand-ins that refuse, one for each driver not written for this part
    # (NP-SW-CI-001 §4.18.4).  The i.MX RT1062 sources they replace (np_dfu.c,
    # with np_flexram.c and np_dcp.c) are in no image, and are kept for their host
    # tests until the port removes them.
    src/np_dfu_unbuilt.c
    src/np_rpmb_key_unbuilt.c     # RPMB key source: decided (option A), not built (REQ-RPMBK-01, docs/human-input/oi-priv-32-rpmb-key-source.md)
    # The RPMB MAC (np_rpmb_hmac_sha256) is not a C source: it is no_std Rust
    # from common/npps-boot, linked below (OI-SW02-01, REQ-SW02-16 (e)).
)

# Monocypher 4.0.2 — Ed25519 verify for np_signature.c (NP-SW-CI-001
# OI-SWCI-15).  The same vendored SOUP the safety MCU links through np_crypto,
# compiled here directly: np_crypto's own np_sha256/np_crc32 would collide with
# np_signature.c's, and the bootloader needs nothing else from it.  Monocypher
# includes only <stddef.h> and <stdint.h>, so -nostdlib costs it nothing.
set(NP_BL_MONOCYPHER ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/vendor/monocypher)
set(NP_BL_MONOCYPHER_SOURCES
    ${NP_BL_MONOCYPHER}/monocypher.c
    ${NP_BL_MONOCYPHER}/monocypher-ed25519.c
)
# SOUP: -w on these two sources only, the Monocypher precedent in
# firmware/crypto.  No first-party translation unit loses a diagnostic.
set_source_files_properties(${NP_BL_MONOCYPHER_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")

if(CMAKE_CROSSCOMPILING)

add_executable(np_bootloader ${BOOTLOADER_SOURCES} ${NP_BL_MONOCYPHER_SOURCES})

# OI-SWCI-35, closed 2026-09-01.  CMake gives a cross-compiled executable no
# suffix, so this target produced a file named `np_bootloader` while the block
# comment at the top of this file, NP-SW-CI-001 and the workflow all called it
# `np_bootloader.elf`.  firmware-cross-build.yml's "Report image size" step is
# `find build/cross -name '*.elf' | xargs -r arm-none-eabi-size`, and a glob
# matching nothing piped to `xargs -r` exits 0 — so that step has reported on
# zero files, and passed, since it was written.  Phase 7 found and fixed the
# same defect on the Class C leg (np_safety_mcu) and raised this one rather than
# fixing it out of scope.  Phase 8 works on this leg, so it is fixed here, on
# both sides: the suffix below AND an explicit file-count assertion in the
# workflow, because either alone is a single point of silent failure.
set_target_properties(np_bootloader PROPERTIES SUFFIX ".elf")

target_include_directories(np_bootloader PRIVATE include ${NP_BL_MONOCYPHER}
    ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include)     # np_platform_device.h
# ST's headers, SYSTEM so their own diagnostics do not meet -Werror.
target_compile_definitions(np_bootloader PRIVATE STM32N657xx)
target_include_directories(np_bootloader SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/stm32n6/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../vendor/cmsis6_core/Include)

# ── Compiler flags ─────────────────────────────────────────────────────────
target_compile_options(np_bootloader PRIVATE
    ${NP_MAIN_CPU_FLAGS}            # firmware/cmake/arm-none-eabi.cmake
    -std=c11
    -Wall
    -Wextra
    -Werror
    -Wno-unused-parameter          # intentional in some HAL stubs
    -O2                             # optimise for size+speed balance
    -ffunction-sections            # dead code elimination
    -fdata-sections
    -fno-common
    -ffreestanding
    -fno-builtin
    -fstack-usage                  # generate .su files for stack analysis
    # Security hardening
    -fno-stack-protector           # no libc in bootloader
    -fwrapv                        # defined signed integer overflow
)

# ── np_mem.c: suppress loop-idiom recognition ──────────────────────────────
# NP-SW-CI-001 §4.2.  At -O2, -ftree-loop-distribute-patterns rewrites a naive
# byte-copy or byte-fill loop into a call to memcpy/memset — including when
# that loop is the body of memcpy/memset itself.  The result LINKS, and
# recurses until the 8 KiB stack is gone.
#
# Applied per-source, not to the target: every other bootloader translation
# unit is entitled to the optimisation, and the risk is confined to the one
# file that defines the primitives the pass would call.
#
# Measured 2026-08-09 on ARM GNU 14.2.1 (cortex-m7, hard float) against these
# exact loops: plain -O2 emits a memset call; adding -fno-builtin suppresses
# it.  So the bootloader's existing -fno-builtin above already covers this on
# THIS compiler.  That is an implementation detail of how GCC's loop
# distribution looks up an implicit builtin declaration, it is not a
# guarantee, and the host-test build is a different compiler at different
# flags.  Belt and braces, on a failure mode that is silent and fatal.
set_source_files_properties(src/np_mem.c
    PROPERTIES COMPILE_OPTIONS "-fno-tree-loop-distribute-patterns")

# ── Linker flags ────────────────────────────────────────────────────────────
set(LINKER_SCRIPT
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/bootloader_stm32n657.ld")
set_target_properties(np_bootloader PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})

target_link_options(np_bootloader PRIVATE
    ${NP_MAIN_CPU_FLAGS}            # firmware/cmake/arm-none-eabi.cmake
    -T ${LINKER_SCRIPT}
    -nostdlib                       # no libc, no libgcc startup
    -nostartfiles
    -nodefaultlibs
    -Wl,--gc-sections               # remove unused sections
    -Wl,--print-memory-usage        # report the first-stage space used
    -Wl,-Map=${CMAKE_BINARY_DIR}/np_bootloader.map  # linker map for review
    -Wl,--no-warn-rwx-segments      # the image runs from the RAM it is loaded to
)

# ── The RPMB MAC: no_std Rust from common/npps-boot (OI-SW02-01) ──────────
# HMAC-SHA256 is cryptographic, so it is written once, in Rust, in the shared
# core (CLAUDE.md §22); the principal chose to link it here as no_std Rust
# (OI-SW02-01, 2026-12-10, option B of
# docs/human-input/oi-sw02-01-rpmb-mac-in-the-bootloader.md). Cargo builds the
# crate as a static library for the Cortex-M55 with the `bootloader` profile
# (opt-level "s", common/Cargo.toml) and the C link takes it like any archive.
#
#   --locked   the versions in common/Cargo.lock, never a newer one
#              (NP-SOUP-RUST-001 §4), so this build cannot move a crate.
#   c-abi      exports np_rpmb_hmac_sha256; the apps' builds leave it off.
#   target-cpu cortex-m55, the -mcpu above, so the archive's build attributes
#              match the C objects'.
#
# The archive's memcpy/memset/memcmp/memmove are weak (Rust's
# compiler_builtins), so np_mem.c's strong definitions win the link. No panic
# path is reachable from the entry (common/npps-boot/src/lib.rs, header); the
# workflow asserts the linked image holds no panic handler, so a change that
# made one reachable fails CI.
find_program(CARGO cargo REQUIRED)
set(NP_BL_RUST_TARGET thumbv8m.main-none-eabihf)
set(NP_BL_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../common)
set(NP_BL_RUST_DIR   ${CMAKE_BINARY_DIR}/npps-boot)
set(NP_BL_RUST_LIB   ${NP_BL_RUST_DIR}/${NP_BL_RUST_TARGET}/bootloader/libneurone_npps_boot.a)
file(GLOB NP_BL_RUST_SOURCES CONFIGURE_DEPENDS ${NP_BL_COMMON_DIR}/npps-boot/src/*.rs)
add_custom_command(
    OUTPUT ${NP_BL_RUST_LIB}
    COMMAND ${CMAKE_COMMAND} -E env "RUSTFLAGS=-C target-cpu=cortex-m55"
            ${CARGO} build --locked
                --manifest-path ${NP_BL_COMMON_DIR}/Cargo.toml
                -p neurone-npps-boot --features c-abi
                --target ${NP_BL_RUST_TARGET} --profile bootloader
                --target-dir ${NP_BL_RUST_DIR}
    DEPENDS ${NP_BL_RUST_SOURCES}
            ${NP_BL_COMMON_DIR}/npps-boot/Cargo.toml
            ${NP_BL_COMMON_DIR}/Cargo.toml
            ${NP_BL_COMMON_DIR}/Cargo.lock
    COMMENT "Building the RPMB MAC (common/npps-boot, no_std Rust) for ${NP_BL_RUST_TARGET}"
    VERBATIM
)
add_custom_target(np_bootloader_npps_boot DEPENDS ${NP_BL_RUST_LIB})
add_dependencies(np_bootloader np_bootloader_npps_boot)
target_link_libraries(np_bootloader PRIVATE ${NP_BL_RUST_LIB})

# ── Post-build: generate .bin and .hex ─────────────────────────────────────
find_program(OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(SIZE    arm-none-eabi-size    REQUIRED)

add_custom_command(TARGET np_bootloader POST_BUILD
    COMMAND ${OBJCOPY} -O binary
            $<TARGET_FILE:np_bootloader>
            ${CMAKE_BINARY_DIR}/np_bootloader.bin
    COMMAND ${OBJCOPY} -O ihex
            $<TARGET_FILE:np_bootloader>
            ${CMAKE_BINARY_DIR}/np_bootloader.hex
    COMMAND ${SIZE} --format=sysv $<TARGET_FILE:np_bootloader>
    COMMENT "Generating np_bootloader.bin and np_bootloader.hex"
)

# ── The STM32N657's RPMB key source: compile check ─────────────────────────
# OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-09.  This image is the STM32N657's
# but does not link np_rpmb_key_n6.c yet: it keeps np_rpmb_key_unbuilt.c, whose
# key is always refused, until the register binding and the seal at the hand-over
# are written (OI-FWHUB-55).  An OBJECT library, so the cross build compiles the
# source for its own core and nothing links it.  That change moves the source
# into BOOTLOADER_SOURCES and deletes this.
add_library(np_rpmb_key_n6_check OBJECT src/np_rpmb_key_n6.c)
target_include_directories(np_rpmb_key_n6_check PRIVATE include)
target_compile_options(np_rpmb_key_n6_check PRIVATE
    ${NP_MAIN_CPU_FLAGS}
    -std=c11 -Wall -Wextra -Werror -O2 -ffreestanding -fno-builtin)

endif() # CMAKE_CROSSCOMPILING

# ── Host test build (NOT cross-compiled) ───────────────────────────────────
# NP-SW-CI-001 phase 1.  The bootloader's first host test target: the
# freestanding memory primitives, checked against the host libc as oracle.
#
# NP_MEM_HOST_TEST drops the memcpy/memset alias definitions from np_mem.c, so
# the host libc used as the oracle is not displaced by the code under test —
# and so the tests call np_memcpy/np_memset, names for which the host compiler
# has no builtin to substitute.  Without that, a test could pass having never
# entered this repository's code.
#
# The rest of the bootloader stays cross-compile-only: it is device firmware
# with no host-executable surface.  Adding it here would produce a green check
# that proves nothing.
if(NP_BUILD_TESTS)
    add_executable(np_bootloader_mem_tests
        tests/np_bootloader_mem_tests.c
        src/np_mem.c
    )
    target_include_directories(np_bootloader_mem_tests PRIVATE include)
    target_compile_options(np_bootloader_mem_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g -DNP_MEM_HOST_TEST)

    # Same reasoning as the cross build above, for the host compiler.  -O0 does
    # not run loop distribution today, but the flag is what keeps that true if
    # the host optimisation level is ever raised.  Guarded because clang, which
    # is the host compiler on macOS, rejects the flag outright.
    include(CheckCCompilerFlag)
    check_c_compiler_flag("-fno-tree-loop-distribute-patterns"
                          NP_HAVE_NO_LOOP_DISTRIBUTE)
    if(NP_HAVE_NO_LOOP_DISTRIBUTE)
        set_source_files_properties(src/np_mem.c PROPERTIES COMPILE_OPTIONS
            "-fno-builtin;-fno-tree-loop-distribute-patterns")
    else()
        set_source_files_properties(src/np_mem.c PROPERTIES COMPILE_OPTIONS
            "-fno-builtin")
    endif()

    # ── Application staging limits (NP-SW-CI-001 §4.3, Defect C) ────────────
    # NP_APP_IMAGE_HOST_TEST drops np_app_image.c's linker-symbol readers, which
    # cannot exist on a host.  Deliberately NOT replaced with a host stand-in: a
    # stand-in would let this suite pass while the device's C-to-linker binding
    # was broken, which is the exact failure it exists to catch.  That binding is
    # verified on the linked artifact instead (nm/objdump — see the test header).
    #
    # The test reads the real linker script and evaluates its arithmetic, so the
    # limit it checks the predicate against is the one that actually ships.  The
    # path is passed in rather than discovered at runtime, because ctest runs the
    # binary from the build tree.
    # ── FlexRAM partition encoding (NP-SW-CI-001 §4.10, OI-SWCI-39) ─────────
    # NP_FLEXRAM_HOST_TEST drops np_flexram_apply_partition(), which is three
    # stores to absolute peripheral addresses and means nothing on a host.  As
    # with np_app_image.c above, it is deliberately NOT replaced with a host
    # stand-in: a fake register file would let this suite pass while the real
    # register layout was wrong, which is the one thing it exists to catch.
    # What IS host-checkable — the GPR17 bank-config packing and the GPR14
    # window size codes — is pure arithmetic and is where a silent error would
    # actually live.
    add_executable(np_bootloader_flexram_tests
        tests/np_bootloader_flexram_tests.c
        src/np_flexram.c
    )
    target_include_directories(np_bootloader_flexram_tests PRIVATE include)
    target_compile_options(np_bootloader_flexram_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_compile_definitions(np_bootloader_flexram_tests PRIVATE
        NP_FLEXRAM_HOST_TEST)

    # OI-UINT16-01: the DFU download length bound and the dTD token, both pure (np_dfu_block.h).
    add_executable(np_bootloader_dfu_block_tests tests/np_bootloader_dfu_block_tests.c)
    target_include_directories(np_bootloader_dfu_block_tests PRIVATE include)
    target_compile_options(np_bootloader_dfu_block_tests PRIVATE -std=c11 -Wall -Wextra -O0 -g)

    # OI-PRIV-27 (NP-PRIV-ANALYSIS-004 H7): the eMMC SANITIZE sequence, pure (np_emmc_sanitize.h).
    add_executable(np_bootloader_sanitize_tests tests/np_bootloader_sanitize_tests.c)
    target_include_directories(np_bootloader_sanitize_tests PRIVATE include)
    target_compile_options(np_bootloader_sanitize_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)

    # OI-PRIV-27 (g) (NP-PRIV-ANALYSIS-004): the eMMC erase range check, pure (np_emmc_erase_range.h).
    add_executable(np_bootloader_erase_range_tests tests/np_bootloader_erase_range_tests.c)
    target_include_directories(np_bootloader_erase_range_tests PRIVATE include)
    target_compile_options(np_bootloader_erase_range_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)

    # OI-RESET-01: the eMMC command protocol (identification, switch, erase), pure (np_emmc_proto.h).
    add_executable(np_bootloader_emmc_proto_tests tests/np_bootloader_emmc_proto_tests.c)
    target_include_directories(np_bootloader_emmc_proto_tests PRIVATE include)
    target_compile_options(np_bootloader_emmc_proto_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)

    # OI-FWHUB-55, REQ-SW02-29: the REAL STM32N657 eMMC driver, which both images
    # link, on a model of its registers and of the card.  With it, the REAL RPMB
    # floor store, for the partition it must restore.
    add_executable(np_emmc_sdmmc_tests
        tests/np_emmc_sdmmc_tests.c        # includes np_emmc_sdmmc.c, to reset its state
        src/np_rollback_store_rpmb.c
    )
    target_include_directories(np_emmc_sdmmc_tests PRIVATE include
        ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include)
    target_compile_options(np_emmc_sdmmc_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)
    target_compile_definitions(np_emmc_sdmmc_tests PRIVATE NP_EMMC_HOST_TEST)

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-08: the DCP block and key mux, the
    # real np_dcp.c against a register model in the test (np_dcp.h).
    add_executable(np_bootloader_dcp_tests tests/np_bootloader_dcp_tests.c src/np_dcp.c)
    target_include_directories(np_bootloader_dcp_tests PRIVATE include)
    target_compile_options(np_bootloader_dcp_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)

    # OI-RESET-04, REQ-SW02-20: the random number driver on a model of the
    # STM32N657's generator (platform/include/np_rng_n657.h).
    add_executable(np_bootloader_trng_tests tests/np_bootloader_trng_tests.c)
    target_include_directories(np_bootloader_trng_tests PRIVATE include
        ${CMAKE_CURRENT_SOURCE_DIR}/../platform/include)
    target_compile_options(np_bootloader_trng_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)

    # OI-SWCI-15 adds np_signature.c (which the post-copy gate calls) and
    # Monocypher, which is both np_signature.c's verifier and the test's signer.
    # The test key is force-included so np_signature.c verifies against a key
    # the test holds the private half of; the cross build never sees that header.
    add_executable(np_bootloader_app_image_tests
        tests/np_bootloader_app_image_tests.c
        src/np_app_image.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    set_source_files_properties(src/np_signature.c tests/np_bootloader_app_image_tests.c
        PROPERTIES COMPILE_OPTIONS
        "-include;${CMAKE_CURRENT_SOURCE_DIR}/tests/np_bootloader_test_key.h")
    target_include_directories(np_bootloader_app_image_tests PRIVATE include
        ${NP_BL_MONOCYPHER}
        ${CMAKE_CURRENT_SOURCE_DIR}/../crypto/tests)   # np_ed25519_small_order_vectors.h (T11, REQ-SW02-06)
    target_compile_options(np_bootloader_app_image_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_compile_definitions(np_bootloader_app_image_tests PRIVATE
        NP_APP_IMAGE_HOST_TEST
        NP_BOOT_SRC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src"
        NP_LINKER_SCRIPT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/linker/bootloader_stm32n657.ld")

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-15: anti-rollback.  The REAL
    # np_ota.c (application side) and np_ota_boot.c (bootloader side: the boot
    # trial, USB DFU's floor check, the raise from a confirmation, the
    # hand-over) and np_signature.c, against a sparse fake eMMC, a fake warm-reset
    # store, a fake hand-over block and a fake floor store that counts its
    # calls, defined in the test.  The test key is force-included as for
    # np_bootloader_app_image_tests.  The device build's RPMB key source
    # (np_rpmb_key_unbuilt.c, REQ-RPMBK-01) is linked as is: it must fail, and
    # leave no key material behind.
    add_executable(np_bootloader_rollback_tests
        tests/np_bootloader_rollback_tests.c
        src/np_ota.c
        src/np_ota_boot.c
        src/np_rollback.c
        src/np_rpmb_key_unbuilt.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    set_source_files_properties(tests/np_bootloader_rollback_tests.c
        PROPERTIES COMPILE_OPTIONS
        "-include;${CMAKE_CURRENT_SOURCE_DIR}/tests/np_bootloader_test_key.h")
    target_include_directories(np_bootloader_rollback_tests PRIVATE include
        ${NP_BL_MONOCYPHER})
    target_compile_options(np_bootloader_rollback_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # OI-NVRAM-32, REQ-SW02-24 (d): the REAL np_boot_selector.c, and
    # REQ-SW02-28: the REAL np_warm_store.c under it, on a model of the
    # registers the test defines (NP_WARM_STORE_HOST_TEST).
    add_executable(np_bootloader_boot_selector_tests
        tests/np_bootloader_boot_selector_tests.c
        src/np_boot_selector.c
        src/np_warm_store.c
    )
    target_include_directories(np_bootloader_boot_selector_tests PRIVATE include)
    target_compile_options(np_bootloader_boot_selector_tests PRIVATE -std=c11 -Wall -Wextra -Werror -O0 -g)
    target_compile_definitions(np_bootloader_boot_selector_tests PRIVATE NP_WARM_STORE_HOST_TEST)

    # OI-NVRAM-32, REQ-SW02-24 (review branch for #1500): a power cut at every
    # step of the bank commit, the confirmation and a bank rewrite.  The REAL
    # np_ota_boot.c, np_ota.c, np_rollback.c and np_signature.c against a fake
    # eMMC that tears or drops the k-th write, a fake store that a power removal
    # resets, and a fake floor store, defined in the test.
    add_executable(np_bootloader_bank_commit_cut_tests
        tests/np_bootloader_bank_commit_cut_tests.c
        src/np_ota.c
        src/np_ota_boot.c
        src/np_rollback.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    set_source_files_properties(tests/np_bootloader_bank_commit_cut_tests.c
        PROPERTIES COMPILE_OPTIONS
        "-include;${CMAKE_CURRENT_SOURCE_DIR}/tests/np_bootloader_test_key.h")
    target_include_directories(np_bootloader_bank_commit_cut_tests PRIVATE include
        ${NP_BL_MONOCYPHER})
    target_compile_options(np_bootloader_bank_commit_cut_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-15 (d): the same test source
    # with NP_OTA_APP_ONLY, linking the application-side np_ota.c with NO floor
    # store, no np_rollback.c, no np_ota_boot.c and no RPMB key source.  If the
    # application-side OTA code ever calls anything that reads or raises the
    # floor, this target stops linking.  It runs the application-side tests.
    add_executable(np_bootloader_ota_app_tests
        tests/np_bootloader_rollback_tests.c
        src/np_ota.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    target_include_directories(np_bootloader_ota_app_tests PRIVATE include
        ${NP_BL_MONOCYPHER})
    target_compile_options(np_bootloader_ota_app_tests PRIVATE
        -std=c11 -Wall -Wextra -O0 -g)
    target_compile_definitions(np_bootloader_ota_app_tests PRIVATE NP_OTA_APP_ONLY)

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-SW02-16: the rollback floor on the
    # eMMC's RPMB.  The REAL np_rpmb.c (frame protocol), np_rollback_store_rpmb.c
    # and np_rollback.c, against a fake RPMB device, a fake key and a fake
    # entropy source in the test.  The MAC is an HMAC the test builds on
    # np_signature.c's SHA-256 and checks against RFC 4231 first.
    add_executable(np_bootloader_rpmb_tests
        tests/np_bootloader_rpmb_tests.c
        src/np_rpmb.c
        src/np_rollback_store_rpmb.c
        src/np_rollback.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    target_include_directories(np_bootloader_rpmb_tests PRIVATE include
        ${NP_BL_MONOCYPHER})
    target_compile_options(np_bootloader_rpmb_tests PRIVATE
        -std=c11 -Wall -Wextra -Werror -O0 -g)
    # NP_ROLLBACK_STORE_HOST_TEST exposes the store's key buffer, so the test
    # can see it is zero after use and after np_rollback_store_wipe()
    # (REQ-SW02-15 (f)).  The device build has no such accessor.
    target_compile_definitions(np_bootloader_rpmb_tests PRIVATE NP_ROLLBACK_STORE_HOST_TEST)

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-07; OI-SW02-01, REQ-SW02-23:
    # common/npps-boot's C entries, from C.  The HOST build of the same crate the
    # device links (the cross build above), so this needs cargo for the host
    # target only, which every host-test job installs at the pinned version.
    #   - np_rpmb_key_derive(): its refusals wipe the key.  Its vectors (RFC 4493,
    #     NIST CAVP, an independent implementation) are in the crate's own
    #     tests/rpmb_kdf.rs, which has a software AES.
    #   - np_sha256() (np_signature.c, image hashes) pinned to the crate's SHA-256
    #     while the bootloader holds both (OI-SW02-01 §6, OI-SW02-04).
    #   - np_rpmb_hmac_sha256() through the C ABI, against RFC 4231.
    find_program(NP_CARGO_HOST cargo)
    if(NOT NP_CARGO_HOST)
        message(FATAL_ERROR
            "cargo not found: np_bootloader_rpmb_kdf_tests links the host build of "
            "common/npps-boot (OI-PRIV-32). Install the Rust toolchain in .github/toolchain.json.")
    endif()
    set(NP_BL_HOST_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../common)
    set(NP_BL_HOST_RUST_DIR   ${CMAKE_CURRENT_BINARY_DIR}/npps-boot-host)
    set(NP_BL_HOST_RUST_LIB   ${NP_BL_HOST_RUST_DIR}/bootloader/libneurone_npps_boot.a)
    file(GLOB NP_BL_HOST_RUST_SOURCES CONFIGURE_DEPENDS ${NP_BL_HOST_COMMON_DIR}/npps-boot/src/*.rs)
    add_custom_command(
        OUTPUT ${NP_BL_HOST_RUST_LIB}
        COMMAND ${NP_CARGO_HOST} build --locked --quiet
                    --manifest-path ${NP_BL_HOST_COMMON_DIR}/Cargo.toml
                    -p neurone-npps-boot --features c-abi --profile bootloader
                    --target-dir ${NP_BL_HOST_RUST_DIR}
        DEPENDS ${NP_BL_HOST_RUST_SOURCES}
                ${NP_BL_HOST_COMMON_DIR}/npps-boot/Cargo.toml
                ${NP_BL_HOST_COMMON_DIR}/Cargo.toml
                ${NP_BL_HOST_COMMON_DIR}/Cargo.lock
        COMMENT "Building common/npps-boot (no_std Rust) for the host tests"
        VERBATIM
    )
    add_custom_target(np_bootloader_npps_boot_host DEPENDS ${NP_BL_HOST_RUST_LIB})
    add_executable(np_bootloader_rpmb_kdf_tests
        tests/np_bootloader_rpmb_kdf_tests.c
        src/np_signature.c
        ${NP_BL_MONOCYPHER_SOURCES}
    )
    add_dependencies(np_bootloader_rpmb_kdf_tests np_bootloader_npps_boot_host)
    target_include_directories(np_bootloader_rpmb_kdf_tests PRIVATE include ${NP_BL_MONOCYPHER})
    target_compile_options(np_bootloader_rpmb_kdf_tests PRIVATE
        -std=c11 -Wall -Wextra -Werror -O0 -g)
    # A host static library that links Rust's std needs the platform's thread,
    # dynamic-loading and maths libraries (rustc --print native-static-libs).
    target_link_libraries(np_bootloader_rpmb_kdf_tests PRIVATE
        ${NP_BL_HOST_RUST_LIB} ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_bootloader_rpmb_kdf_tests PRIVATE pthread m)
    endif()

    # OI-PRIV-32 (NP-PRIV-ANALYSIS-004), REQ-RPMBK-09, REQ-RPMBK-10: the STM32N657's
    # RPMB key source.  The real np_rpmb_key_n6.c and the real Rust derivation
    # against a fake BSEC and SAES.
    add_executable(np_bootloader_rpmb_key_tests
        tests/np_bootloader_rpmb_key_tests.c
        src/np_rpmb_key_n6.c
    )
    add_dependencies(np_bootloader_rpmb_key_tests np_bootloader_npps_boot_host)
    target_include_directories(np_bootloader_rpmb_key_tests PRIVATE include)
    target_compile_options(np_bootloader_rpmb_key_tests PRIVATE
        -std=c11 -Wall -Wextra -Werror -O0 -g)
    target_link_libraries(np_bootloader_rpmb_key_tests PRIVATE
        ${NP_BL_HOST_RUST_LIB} ${CMAKE_DL_LIBS})
    if(UNIX AND NOT APPLE)
        target_link_libraries(np_bootloader_rpmb_key_tests PRIVATE pthread m)
    endif()
endif()
