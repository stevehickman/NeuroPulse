# Vendored ST STM32N6 device layer (STM32N657) — NeurOne integration notes

**cmsis-device-n6 v1.4.0**, the CMSIS device layer for the **SW-02 main processor**
(ST STM32N657, Cortex-M55). **IEC 62304 Class B SOUP.** Formal records: `VERSION`
and NP-SW-001 §9.4. Seven files and a licence; read `VERSION` before adding another.

Linked into `np_application` (`firmware/application/CMakeLists.txt`). The
bootloader is still built for the i.MX RT1062 and uses none of it
(NP-SW-CI-001 §4.16).

## How to use it

| Need | Use |
|---|---|
| Device define | `STM32N657xx` |
| Header, in first-party code | `np_platform_device.h` (`firmware/platform/include/`), which refuses a file built without `-mcmse` |
| Include paths | `Include/`, `Include/Templates/`, `../cmsis6_core/Include/` |
| Compiler flags | `NP_MAIN_CPU_FLAGS` (`firmware/cmake/arm-none-eabi.cmake`) |
| `SystemInit()` | `Source/Templates/system_stm32n6xx_s.c` |
| Vector table, `Reset_Handler` | `Source/Templates/gcc/startup_stm32n657xx.s` |
| FreeRTOS port | `../freertos/portable/GCC/ARM_CM55_NTZ/non_secure/` |

**Never put `../cmsis_core/Include/` on the same include path.** It is CMSIS 5 for
SW-01, and its `cmsis_gcc.h`, `cmsis_compiler.h` and
`cmsis_version.h` have the same names as the CMSIS 6 ones.

## Secure state only

The files chosen assume SW-02 runs entirely in the Secure state, with no
Non-secure image: `system_stm32n6xx_s.c` plus ST's partition template unedited.
**That template does not disable the SAU:** it leaves `SAU->CTRL` as the previous
boot stage left it, so the bootloader must hand over with the SAU disabled and
`ALLNS` 0 (ST's header: "All Memory is Secure"). `-mcmse` is required; without it `SCB_NS` is undeclared
and `system_stm32n6xx_s.c` does not compile. FreeRTOS's NTZ port matches this with
`configENABLE_TRUSTZONE 0` and `configRUN_FREERTOS_SECURE_ONLY 1` (its directory is
called `non_secure` upstream whichever state it runs in).

## What the startup file needs from the linker script and the image

- `_sstack` (loaded into `MSPLIM`) and `_estack`; `_sidata`, `_sdata`, `_edata`;
  `_sbss`, `_ebss`. The vector table is in section `.isr_vector`.
- It always calls `__libc_init_array` before `main`. The MCUX startup had a switch
  to skip the C library; this one has none, so the image must supply that call's
  dependencies (newlib's version calls `_init`). `np_app_startup.c` supplies an
  empty one, and the linker script refuses an image with a constructor.
- It clears one `.bss` and copies one `.data`. A second region is first-party work.
- `SystemInit()` runs before `.data` is copied and `.bss` is cleared. It sets
  neither the clock tree nor the caches.

## Not decided here

The clock configuration, the HAL/LL subset and the bootloader's startup pair
(`*_fsbl`) are not vendored: `VERSION` says why. The linker script is NeurOne's,
`firmware/application/linker/app_stm32n657.ld`.
