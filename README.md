# EM04 Damper Motor Card (DMC) — Slave Firmware & Documentation Hub

> **Hardware Target:** EM04 Custom PCB — Damper Motor Card (**STM32U585ZIT6Q**, LQFP144, 160 MHz)  
> **Master Firmware Companion:** [STM32_MASTER_CONTROLLER](../STM32_MASTER_CONTROLLER/docs/README.md)  
> **Quick Edit Guide:** [../CODE_EDIT_USER_MANUAL.md](../CODE_EDIT_USER_MANUAL.md) and [`Core/Inc/board_config.h`](Core/Inc/board_config.h)

---

## 1. System Role

```text
   [ EM04 MASTER CONTROL CARD (MCC) ]        USART1 (PB6/PG10)         [ EM04 DAMPER MOTOR CARD (DMC) ]
     STM32U585QII6 @ 160 MHz            ◄═══════════════════════════►    STM32U585ZIT6Q @ 160 MHz
     Reads Load/Moment/Knee/IMU/Batt     or FDCAN1 (PB8/PB9)             • Dual DRV8411A H-Bridges (TIM3 PC6..PC9)
     Sends SWING/STANCE or Dual Cmd                                      • 1 kHz Dual PID + 5th-Order Poly (PA5/PA6)
                                                                         • Current Sense & nFAULT (PB0/PA7/PG7)
                                                                         • UART4 VCP (PC10/PC11) ──► Slave Studio GUI
```

---

## 2. EM04 Production Feature Summary

| Subsystem | Pin / Peripheral | Notes |
|---|---|---|
| **MCU Supply** | `PWR_LDO_SUPPLY` (default) | Switchable `DMC_USE_SMPS_SUPPLY` in `board_config.h` (`VDDIO2` & `VDDA` enabled at boot) |
| **Dual Motor PWM** | `TIM3_CH1..4` on **`PC6..PC9`** (`40 kHz`) | Dual **DRV8411A** H-bridges (`M1_IN1/2`, `M2_IN1/2`, coast on `0/0`) |
| **Hardware/SW Fault** | **`PG7`** (`M12_NFAULT` low) + `PB0`/`PA7` (`IPROPI`) | Auto-stops motors & resets PID on `nFAULT` or `> 320 mA`; clear via `CLEAR_FAULT` |
| **Damper Sensors** | **`PA5`** (`DA1_IN`), **`PA6`** (`DA2_IN`) | 5th-order polynomial calibration + Flash (`0x080FE000`); alt `SIN/COS` (`PB1/PC0`) via `DMC_SENSOR_MODE_SINCOS` |
| **PC Tuning GUI VCP** | **`UART4`** (`PC10`/`PC11`, AF8, `115200`) | Switchable to `USART3`/`USART2` (`DMC_VCP_PORT`) + TX/RX swap (`DMC_VCP_SWAP_TXRX`) |
| **Master Inter-Link** | **`USART1`** (`PB6` TX / `PG10` RX) | Switchable to `FDCAN1` (`PB8`/`PB9`, `PE0`/`PE2` TCAN334) via `DMC_MASTER_LINK_CAN` |
| **Enables** | `PH1`, `PF13`, `PG0`, `PE7`, `PA3`, `PD10` | Powers sensor LDOs, op-amps, and 12 V charge pump before ADC/motor start |

---

## 3. Documentation Index

| Document | Description |
|---|---|
| [../CODE_EDIT_USER_MANUAL.md](../CODE_EDIT_USER_MANUAL.md) | **Where & how to edit any setting** (pins, LDO/SMPS, UART/CAN, PID, poly, overcurrent) |
| [docs/README.md](docs/README.md) | Beginner-friendly system overview & feature guide |
| [docs/SYSTEM_ARCHITECTURE.md](docs/SYSTEM_ARCHITECTURE.md) | EM04 DMC architecture, 1 kHz / 100 Hz / 20 Hz timing loops, block diagrams |
| [docs/WIRING_AND_CONNECTIONS.md](docs/WIRING_AND_CONNECTIONS.md) | Complete EM04 DMC pinout table, DRV8411A drive truth table, `DMC <-> MCC` wiring |
| [docs/COMMUNICATION_PROTOCOL.md](docs/COMMUNICATION_PROTOCOL.md) | `USART1`/`FDCAN1` Master binary protocol & `UART4` VCP 20 Hz JSON telemetry (`i1`, `i2`, `nfault`) |
| [docs/DEMO_SETUP_AND_TESTING_GUIDE.md](docs/DEMO_SETUP_AND_TESTING_GUIDE.md) | Step-by-step STM32CubeIDE build, Slave Studio GUI bench test & Master integration |
| [docs/DUAL_PID_CONTROLLER.md](docs/DUAL_PID_CONTROLLER.md) | 1 kHz dual PID controller math, anti-windup, gain clamping |
| [docs/5TH_ORDER_POLYNOMIAL_CALIBRATION.md](docs/5TH_ORDER_POLYNOMIAL_CALIBRATION.md) | Horner's rule linearizer & Flash sector layout (`0x080FE000`) |
