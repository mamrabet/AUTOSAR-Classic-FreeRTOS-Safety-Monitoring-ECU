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
| BSW Services (src/bsw/services/)                      |
|   UartCli | AppDem | AppCom | WdgM | PerfBench (DWT)  |
+-------------------------------------------------------+
| ECU Abstraction (src/bsw/ecual/)                      |
|   IoHwAb (P3T1750, FXLS8964, I/O) | CanIf (Callbacks) |
+-------------------------------------------------------+
| FreeRTOS Kernel (src/os/)    | 10/50/100 ms + Task_Cli|
+-------------------------------------------------------+
| MCAL (NXP RTD Drivers)       | Mcu, Port, Dio, Gpt,   |
|   Platform, Mcl, Pwm, Adc, I2c, Uart, Mem_43_INFLS,   |
|   Can_43_FLEXCAN, Wdg_43_Instance0 (SWT_0)            |
+-------------------------------------------------------+
| Hardware (S32K344 Silicon)   | Cortex-M7 Lockstep     |
+-------------------------------------------------------+
```

## Implemented Features (M0–M6)

- **Real-Time Multitasking (`FreeRTOS`):** Preemptive `10 ms` (Prio 3), `50 ms` (Prio 2), `100 ms` (Prio 1), and event-driven `Task_Cli` (Prio 1) tasks using `vTaskDelayUntil`, mutex-protected `RTE` signals, and stack-overflow / malloc-failed safety hooks.
- **Sensors & Actuators (`MCAL` + `ECUAL`):**
  - **Potentiometer (`ADC0_P7`):** 14-bit SAR ADC scaled to `0–100%` load demand.
  - **RGB LED (`eMIOS_1` CH12/13/14 + CH23 Bus A):** 1 kHz synchronized PWM color mixing and breathing animations.
  - **Temperature (`P3T1750DP`) & Accelerometer (`FXLS8964AF`):** Mutex-serialized `LPI2C_1` (`PTC6`/`PTC7`) sensor drivers.
- **ECU State Machine (`Swc_ModeManager` + `Swc_HmiLed`):**
  - `NORMAL` (Green) ↔ `ECO` (Blue) via **SW2**, brightness tracking load demand.
  - `WARNING` (Yellow breathing) on high temperature (`>= 34.0 °C`) or high load (`>= 80%`) with hysteresis recovery.
  - `SAFE_STATE` (Fast Red flashing) latched on impact (`>= 2.5g`), cleared via **SW3** or `CLEAR_DTC`.
- **Diagnostics & Networking (`BSW Services` + `MCAL`):**
  - **Diagnostic CLI (`LPUART_6` @ `115200 8N1`):** Interrupt-driven RX (`LPUART6_IRQn` → FreeRTOS Queue) supporting `HELP`, `READ_LIVE`, `INJECT_FAULT`, `INJECT_SENSOR_FAULT`, `READ_DTC`, `CLEAR_DTC`, `CAN_TEST`, `HANG_TEST`, `BENCH_REPORT`, and `BENCH_RESET`.
  - **Persistent DTC Memory (`AppDem` + `Mem_43_INFLS`):** Stores ISO-14229-style DTC status bytes and occurrence counters in internal Data Flash (`0x10000000`) with magic + XOR checksum validation across power cycles.
  - **FlexCAN Internal Loopback (`AppCom` + `CanIf` + `Can_43_FLEXCAN`):** Packs live ECU mode, temperature, load, flags, rolling counter, and XOR checksum into 8-byte Standard CAN frame `0x120` and verifies hardware TX/RX loopback via `CAN_TEST`.
- **Functional Safety (`WdgM` + `Wdg_43_Instance0` / `SWT_0`):**
  - **Hardware Watchdog (`SWT_0` @ 32 kHz `SIRC_CLK`, 2.0 s timeout):** Independent of the 160 MHz PLL; automatically hard-resets the S32K344 on firmware deadlock (verified via `HANG_TEST`).
  - **Alive Supervision (`WdgM`):** Monitors checkpoints from `Task_10ms`, `Task_50ms`, and `Task_100ms` every 100 ms and services `SWT_0` only when all supervised tasks are healthy.
  - **Sensor Plausibility (`Swc_ThermalMonitor`):** Rejects I²C errors or out-of-range temperatures (`< -40.0 °C` or `> +125.0 °C`), logging `DEM_EVENT_SENSOR_FAULT` (`0x0301`) to Data Flash and latching `SAFE_STATE`.
- **Performance Benchmarking (`PerfBench` + Cortex-M7 `DWT->CYCCNT`):**
  - 6.25 ns hardware cycle-counter profiling of per-task WCET, `10 ms` release jitter, ISR-to-Task wake-up latency, CPU load %, FreeRTOS stack high-water marks, and heap usage via `BENCH_REPORT`.

## Verified Hardware Benchmarks (160 MHz Cortex-M7)

| Metric / Task | Min | Avg | Max / WCET | CPU / Margin |
| :--- | :---: | :---: | :---: | :---: |
| **`Task_10ms`** (Prio 3 — Impact) | 4.5 µs | 7.9 µs | 266.3 µs | 0.07% |
| **`Task_50ms`** (Prio 2 — Mode + HMI) | 38.7 µs | 40.2 µs | 43.2 µs | 0.08% |
| **`Task_100ms`** (Prio 1 — Thermal + WdgM) | 576.4 µs | 577.6 µs | 589.5 µs | 0.57% |
| **Total Periodic CPU Load** | — | — | — | **0.72%** |
| **`Task_10ms` Release Jitter** (2,158 samples) | 0.0 µs | **0.2 µs** | **2.0 µs** | 0.02% of 10 ms |
| **ISR → Task Wake Latency** (`LPUART6` → `Task_Cli`) | **7.9 µs** | 24.4 µs | 94.0 µs | Preemption-bounded |
| **FreeRTOS Heap (`heap_4`)** | — | — | 6,112 B used | 26,656 B / 32,768 B free |

## Milestones

- [x] **M0:** Setup & Bring-up (`v0.0-setup`)
- [x] **M1:** MCAL Basics (`v0.1-mcal`)
- [x] **M2:** FreeRTOS + AUTOSAR Layers (`v0.2-freertos-rte`)
- [x] **M3:** Sensors & ECU Logic (`v0.3-sensors`)
- [x] **M4:** Diagnostics & Networking (`v0.4-diagnostics`)
- [x] **M5:** Functional Safety (`v0.5-safety`)
- [x] **M6:** Performance Benchmarking (`v1.0-benchmark`)
