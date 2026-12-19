# EM04 Damper Motor Card (DMC) — Slave Firmware & Documentation Hub

> **Hardware Target:** EM04 Custom PCB — Damper Motor Card (**`STM32U585ZIT6Q`**, LQFP144, 160 MHz)  
> **Repository:** https://github.com/JithinSreenu/Slave_Motor_Controller_V_0_1  
> **Quick Config:** [`Core/Inc/board_config.h`](Core/Inc/board_config.h) | **Beginner Guide:** [`USER_MANUAL.md`](USER_MANUAL.md)

---

## Ecosystem Repositories & Downloads

| Component | Repository / Download |
|---|---|
| **EM04 Slave Motor Controller (This Repo)** | https://github.com/JithinSreenu/Slave_Motor_Controller_V_0_1 |
| **EM04 Production Master (MCC)** | https://github.com/JithinSreenu/Master_Controller_V_0_1 |
| **`B-U585I-IOT02A` Bench Master** | https://github.com/JithinSreenu/SMT_LMB_BU585_FM_WARE_V_2_0 |
| **Telemetry Studio GUI (`v1.4.6` Source)** | https://github.com/JithinSreenu/Prosthetic_Telemetry_Studio_V1_4_6 |
| **Windows Installer (`Setup-1.4.6.exe`)** | [Download from Google Drive (Anyone with link)](https://drive.google.com/file/d/1rQvPAMhU9GvRlzMS0y4KPQJzPj4TyuNd/view?usp=drivesdk) |

---

## 1. System Role

```text
   [ EM04 MASTER (MCC) / B-U585I-IOT02A ]    USART1 (PB6/PG10)     [ EM04 DAMPER MOTOR CARD (DMC) ]
     • Reads Gait Sensors & State FSM      ◄═════════════════════►   STM32U585ZIT6Q @ 160 MHz
     • Sends SWING/STANCE or Dual Cmds       or FDCAN1 (PB8/PB9)     • Dual DRV8411A H-Bridges (TIM3 PC6..PC9 @ 40 kHz)
                                                                     • 1 kHz Dual PID + 5th-Order Poly (PA5/PA6)
                                                                     • Current Sense & nFAULT (PB0/PA7/PG7)
                                                                     • UART4 VCP (PC10/PC11, TP205/TP206) ──► Telemetry Studio
```

---

## 2. EM04 Production Feature Summary

| Subsystem | Pin / Peripheral | Notes |
|---|---|---|
| **MCU Supply** | `PWR_LDO_SUPPLY` (`0` default) | Switchable `DMC_USE_SMPS_SUPPLY` in `board_config.h` (`VDDIO2` & `VDDA` enabled at boot) |
| **Dual Motor PWM** | `TIM3_CH1..4` on **`PC6..PC9`** (`40 kHz`) | Dual **DRV8411A** H-bridges (`M1_IN1/2`, `M2_IN1/2`, Hi-Z coast on `0/0`) |
| **Hardware/SW Fault** | **`PG7`** (`M12_NFAULT` low) + `PB0`/`PA7` (`IPROPI`) | Auto-stops motors & resets PID on `nFAULT` or `> 320 mA`; clear via `CLEAR_FAULT` |
| **Damper Sensors** | **`PA5`** (`DA1_IN`), **`PA6`** (`DA2_IN`) | 5th-order polynomial calibration + Flash (`0x080FE000`); alt `SIN/COS` (`PB1/PC0`) via `DMC_SENSOR_MODE_SINCOS` |
| **PC Tuning GUI VCP** | **`UART4`** (`PC10`/`PC11` on `TP206/TP205`) | Switchable to `USART3`/`USART2` (`DMC_VCP_PORT`) + TX/RX swap (`DMC_VCP_SWAP_TXRX`) |
| **Master Inter-Link** | **`USART1`** (`PB6` TX → `TP304`, `PG10` RX ← `TP305`) | Switchable to `FDCAN1` (`PB8`/`PB9`, `PE1`/`PE3` TCAN334) via `DMC_MASTER_LINK_CAN` |
| **Enables** | `PH1`, `PF13`, `PA3`, `PD10`, `PG0`, `PE9` | Powers 5 V boost, 3.3 V LDO, op-amps, and damper sensors before ADC/motor start |

---

## 3. Documentation Index

| Document | Description |
|---|---|
| **[`USER_MANUAL.md`](USER_MANUAL.md)** | **Complete Beginner-to-Engineer User Manual** — ST-LINK vs `MCC INTERFACE` wiring, standalone & Master bench tests, all 14 CLI commands, GUI Studio v1.4.6 guide, fault troubleshooting |
| **[`CHECKING_LOG.md`](CHECKING_LOG.md)** | **Hardware, Schematic & ELF Verification Log** — SysTick vector audit, `B-U585` ↔ DMC checks, `SlaveCard.pdf` test-point polarity, and bench checklist |
| **[`docs/HARDWARE_CHANGES_REQUIRED.md`](docs/HARDWARE_CHANGES_REQUIRED.md)** | **Required Hardware Fixes & Next PCB Rev Checklist** — `VREF+` Pin 31 jumper to `+3.3V_A`, damping resistor, star `GND`, and RC filters |
| **[`CHANGELOG.md`](CHANGELOG.md)** | **Firmware Changelog** — chronological history of all fixes, pin updates, and verified build metrics |
| [`docs/WIRING_AND_CONNECTIONS.md`](docs/WIRING_AND_CONNECTIONS.md) | Complete EM04 DMC pinout, `TP201..TP209` & `TP301..TP306` test points, Master wiring |
| [`docs/SYSTEM_ARCHITECTURE.md`](docs/SYSTEM_ARCHITECTURE.md) | 1 kHz / 100 Hz / 20 Hz timing loops & architecture |
| [`docs/COMMUNICATION_PROTOCOL.md`](docs/COMMUNICATION_PROTOCOL.md) | `USART1`/`FDCAN1` Master binary protocol & `UART4` VCP 20 Hz JSON telemetry |
| [`docs/DEMO_SETUP_AND_TESTING_GUIDE.md`](docs/DEMO_SETUP_AND_TESTING_GUIDE.md) | Step-by-step STM32CubeIDE build & bench guide |
| [`docs/DUAL_PID_CONTROLLER.md`](docs/DUAL_PID_CONTROLLER.md) | 1 kHz dual PID math, anti-windup & limits |
| [`docs/5TH_ORDER_POLYNOMIAL_CALIBRATION.md`](docs/5TH_ORDER_POLYNOMIAL_CALIBRATION.md) | Horner's rule linearizer & Flash storage (`0x080FE000`) |
