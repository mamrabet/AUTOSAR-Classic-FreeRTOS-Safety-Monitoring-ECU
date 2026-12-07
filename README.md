# FRDM-A-S32K344 — AUTOSAR Classic + FreeRTOS Safety & Monitoring ECU

An **Automotive Safety, Thermal & Impact Monitoring ECU** built on the **NXP FRDM-A-S32K344** development board using **NXP Real-Time Drivers (RTD / AUTOSAR MCAL)**, hand-written upper AUTOSAR layers (`IoHwAb`, Services, `RTE`, `SWCs`), and **FreeRTOS**.

## Hardware & Toolchain

- **Target Board:** NXP `FRDM-A-S32K344` (Arm Cortex-M7 Lockstep @ 160 MHz)
- **IDE:** S32 Design Studio for S32 Platform `v3.6.8`
- **SDK / Drivers:** `PlatformSDK_S32K3` (NXP RTD `7.0.1`) + FreeRTOS plugin
- **Compiler:** `GCC 10.2` / `GCC 11.4` (ARM Embedded)
- **Debugger / Serial:** Onboard OpenSDA USB-C (`COM11`)

> **Note:** NXP vendor driver files (`RTD/`), Eclipse workspace metadata (`.metadata/`), and build artifacts (`Debug_FLASH/`, `*.elf`, etc.) are intentionally excluded from Git via `.gitignore`.

## Milestones

- [x] **M0:** Setup & Bring-up (`v0.0-setup`)
- [ ] **M1:** MCAL Basics (`v0.1-mcal`)
- [ ] **M2:** FreeRTOS + AUTOSAR Layers (`v0.2-freertos-rte`)
- [ ] **M3:** Sensors & ECU Logic (`v0.3-sensors`)
- [ ] **M4:** Diagnostics & Networking (`v0.4-diagnostics`)
- [ ] **M5:** Functional Safety (`v0.5-safety`)
- [ ] **M6:** Performance Benchmarking (`v1.0-benchmark`)
