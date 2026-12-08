# FRDM-A-S32K344 — AUTOSAR Classic + FreeRTOS Safety & Monitoring ECU

An **Automotive Safety, Thermal & Impact Monitoring ECU** built on the **NXP FRDM-A-S32K344** development board using **NXP Real-Time Drivers (RTD / AUTOSAR MCAL)**, hand-written upper AUTOSAR layers (`IoHwAb`, Services, `RTE`, `SWCs`), and **FreeRTOS**.

## Hardware & Toolchain

- **Target Board:** NXP `FRDM-A-S32K344` (Arm Cortex-M7 Lockstep @ 160 MHz)
- **IDE:** S32 Design Studio for S32 Platform `v3.6.8`
- **SDK / Drivers:** `PlatformSDK_S32K3` (NXP RTD `7.0.1`) + FreeRTOS Kernel `V11.1.0` (`GCC/ARM_CM7/r0p1`)
- **Compiler:** `GCC 10.2` / `GCC 11.4` (ARM Embedded)
- **Debugger / Serial:** Onboard OpenSDA USB-C (PEMicro + Virtual COM Port)

> **Note:** NXP vendor driver files (`RTD/`), Eclipse workspace metadata (`.metadata/`), and build artifacts (`Debug_FLASH/`, `*.elf`, etc.) are intentionally excluded from Git via `.gitignore`.

## Software Architecture

```text
+-------------------------------------------------------+
| Application Layer (src/app/) | Pure C, zero HW headers|
|   Swc_ImpactDetect (10 ms)   | Swc_ModeManager (50 ms)|
|   Swc_ThermalMonitor (100 ms)| Swc_HmiLed (50 ms)     |
+-------------------------------------------------------+
| RTE (src/rte/)               | Mutex-safe Rte_* API   |
+-------------------------------------------------------+
| ECU Abstraction (IoHwAb)     | P3T1750, FXLS8964, I/O |
+-------------------------------------------------------+
| FreeRTOS Kernel (src/os/)    | 10 / 50 / 100 ms tasks |
+-------------------------------------------------------+
| MCAL (NXP RTD Drivers)       | Mcu, Port, Dio, Gpt,   |
|                              | Platform, Mcl, Pwm,    |
|                              | Adc, I2c               |
+-------------------------------------------------------+
| Hardware (S32K344 Silicon)   | Cortex-M7 Lockstep     |
+-------------------------------------------------------+
```

## Implemented Features (M0–M3)

- **Real-Time Multitasking (`FreeRTOS`):** Preemptive `10 ms` (Prio 3), `50 ms` (Prio 2), and `100 ms` (Prio 1) periodic tasks using `vTaskDelayUntil`, mutex-protected `RTE` signals, and stack-overflow / malloc-failed safety hooks.
- **Sensors & Actuators (`MCAL` + `ECUAL`):**
  - **Potentiometer (`ADC0_P7`):** 14-bit SAR ADC scaled to `0–100%` load demand.
  - **RGB LED (`eMIOS_1` CH12/13/14 + CH23 Bus A):** 1 kHz synchronized PWM color mixing and breathing animations.
  - **Temperature (`P3T1750DP`) & Accelerometer (`FXLS8964AF`):** Mutex-serialized `LPI2C_1` (`PTC6`/`PTC7`) sensor drivers.
- **ECU State Machine (`Swc_ModeManager` + `Swc_HmiLed`):**
  - `NORMAL` (Green) ↔ `ECO` (Blue) via **SW2**, brightness tracking load demand.
  - `WARNING` (Yellow breathing) on high temperature (`>= 34.0 °C`) or high load (`>= 80%`) with hysteresis recovery.
  - `SAFE_STATE` (Fast Red flashing) latched on impact (`>= 2.5g`), cleared via **SW3**.

## Milestones

- [x] **M0:** Setup & Bring-up (`v0.0-setup`)
- [x] **M1:** MCAL Basics (`v0.1-mcal`)
- [x] **M2:** FreeRTOS + AUTOSAR Layers (`v0.2-freertos-rte`)
- [x] **M3:** Sensors & ECU Logic (`v0.3-sensors`)
- [ ] **M4:** Diagnostics & Networking (`v0.4-diagnostics`)
- [ ] **M5:** Functional Safety (`v0.5-safety`)
- [ ] **M6:** Performance Benchmarking (`v1.0-benchmark`)
