# Vendored ST STM32N6 device layer (STM32N657) — compile check
# SOUP — see VERSION and README-NEURONE.md. Document: NP-SW-001 §9.4.
#
# Compiles the vendored Cortex-M55 files so a change to any of them is checked by
# the cross build.  OBJECT libraries on purpose: nothing links them, because
# np_application is still the i.MX RT1062 image.  When the application moves to
# the STM32N657 it compiles these sources itself (and np_freertos takes the CM55
# port), and this file goes.

cmake_minimum_required(VERSION 3.20)

if(NOT CMAKE_CROSSCOMPILING)
    return()
endif()

set(NP_STM32N6_DIR  ${CMAKE_CURRENT_SOURCE_DIR})
set(NP_CMSIS6_DIR   ${CMAKE_CURRENT_SOURCE_DIR}/../cmsis6_core/Include)
set(NP_FREERTOS_VND ${CMAKE_CURRENT_SOURCE_DIR}/../freertos)
set(NP_CM55_PORT    ${NP_FREERTOS_VND}/portable/GCC/ARM_CM55_NTZ/non_secure)

# -mcpu=cortex-m55 selects MVE and the double-precision FPU itself, so no -mfpu.
# -mcmse: the image runs in the Secure state (README-NEURONE.md).
set(NP_CM55_FLAGS -mcpu=cortex-m55 -mthumb -mfloat-abi=hard -mcmse)

add_library(np_stm32n6_device_check OBJECT
    ${NP_STM32N6_DIR}/Source/Templates/system_stm32n6xx_s.c
    ${NP_STM32N6_DIR}/Source/Templates/gcc/startup_stm32n657xx.s)
target_compile_definitions(np_stm32n6_device_check PRIVATE STM32N657xx)
target_include_directories(np_stm32n6_device_check PRIVATE
    ${NP_STM32N6_DIR}/Include
    ${NP_STM32N6_DIR}/Include/Templates
    ${NP_CMSIS6_DIR})
target_compile_options(np_stm32n6_device_check PRIVATE
    ${NP_CM55_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:-std=c11 -Wall -Wextra -O2>)

add_library(np_freertos_cm55_check OBJECT
    ${NP_CM55_PORT}/port.c
    ${NP_CM55_PORT}/portasm.c)
# The ARMv8-M port's switches.  They move into FreeRTOSConfig.h with the
# application; until then FreeRTOSConfig.h serves the Cortex-M7 build.
target_compile_definitions(np_freertos_cm55_check PRIVATE
    configENABLE_FPU=1
    configENABLE_MVE=1
    configENABLE_MPU=0
    configENABLE_TRUSTZONE=0
    configRUN_FREERTOS_SECURE_ONLY=1)
target_include_directories(np_freertos_cm55_check PRIVATE
    ${NP_FREERTOS_VND}/kernel/include
    ${NP_CM55_PORT}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../hub_control/include)
target_compile_options(np_freertos_cm55_check PRIVATE
    ${NP_CM55_FLAGS} -std=c11 -Wall -Wextra -O2 -ffreestanding)
