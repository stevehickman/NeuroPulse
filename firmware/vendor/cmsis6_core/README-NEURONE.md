# Vendored CMSIS-Core(M), CMSIS 6 (Cortex-M55 subset) — NeurOne integration notes

The Cortex-M55 core headers the STM32N657 device header includes, from
**CMSIS_6 v6.2.0**. **IEC 62304 Class B SOUP** for SW-02. The record is `VERSION`;
how to build with it is `../stm32n6/README-NEURONE.md`.

`../cmsis_core/` is a different release (CMSIS_5 5.9.0) for SW-01 (Class C) and the
RT1062 build. The two directories share header names, so never put both on one
include path, and never copy a file from one to the other.
