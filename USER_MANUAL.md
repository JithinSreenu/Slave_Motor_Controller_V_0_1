# EM04 Slave Damper Motor Controller (`STM32_SLAVE_MOTOR_CONTROLLER`) — Complete User Manual

> **Who should read this:** Anyone setting up, flashing, wiring, testing (with or without a Master board), tuning, or troubleshooting the **EM04 Damper Motor Card (DMC — `STM32U585ZIT6Q`)** from scratch.

---

## Table of Contents
1. [Project Ecosystem & Downloads](#1-project-ecosystem--downloads)
2. [How the DMC Board Works](#2-how-the-dmc-board-works)
3. [Board Test Points: Do Not Mix Up `TP205/TP206` vs `TP304/TP305`!](#3-board-test-points-do-not-mix-up-tp205tp206-vs-tp304tp305)
4. [Building & Flashing with ST-LINK](#4-building--flashing-with-st-link)
5. [Setup Option A: Standalone Direct Bench Testing (PC ↔ DMC Only)](#5-setup-option-a-standalone-direct-bench-testing-pc--dmc-only)
6. [Setup Option B: Testing With `B-U585I-IOT02A` Master](#6-setup-option-b-testing-with-b-u585i-iot02a-master)
7. [Setup Option C: Testing With EM04 Production Master (MCC)](#7-setup-option-c-testing-with-em04-production-master-mcc)
8. [Using the Master Simulator & Motor Twin Visualizer (`Studio v1.4.6`)](#8-using-the-master-simulator--motor-twin-visualizer-studio-v146)
9. [Complete Slave CLI Command Reference (All 14 Commands)](#9-complete-slave-cli-command-reference-all-14-commands)
10. [5th-Order Polynomial Calibration & Dual PID Tuning](#10-5th-order-polynomial-calibration--dual-pid-tuning)
11. [Fault Protection (`nFAULT` / Overcurrent) & Troubleshooting](#11-fault-protection-nfault--overcurrent--troubleshooting)

---

## 1. Project Ecosystem & Downloads

| Component | Link |
|---|---|
| **EM04 Slave Motor Controller (This Repo)** | https://github.com/JithinSreenu/Slave_Motor_Controller_V_0_1 |
| **EM04 Production Master (MCC)** | https://github.com/JithinSreenu/Master_Controller_V_0_1 |
| **`B-U585I-IOT02A` Bench Master** | https://github.com/JithinSreenu/SMT_LMB_BU585_FM_WARE_V_2_0 |
| **Telemetry Studio GUI (`v1.4.6` Source)** | https://github.com/JithinSreenu/Prosthetic_Telemetry_Studio_V1_4_6 |
| **Windows Installer (`Setup-1.4.6.exe`)** | [Download on Google Drive](https://drive.google.com/file/d/1rQvPAMhU9GvRlzMS0y4KPQJzPj4TyuNd/view?usp=drivesdk) |

---

## 2. How the DMC Board Works

The DMC receives prosthetic knee position targets (`0 – 100%`) from a Master board (or directly from a PC) and runs two independent closed-loop motor controllers at **1 kHz**:

- **Inputs:** Two damper angle sensors on **`PA5` (`DA1_IN`)** and **`PA6` (`DA2_IN`)**, converted to percentage via user-calibrated **5th-order polynomials** (`a0 + a1*x + a2*x² + ...`).
- **Actuators:** Two **DRV8411A** H-bridges driven by **40 kHz PWM** (`TIM3` on `PC6/PC7` for Motor 1 and `PC8/PC9` for Motor 2).
- **Safety:** Hardware driver fault on **`PG7` (`M12_NFAULT`, active LOW)** + motor current sense (`PB0` & `PA7` `IPROPI`, trips software fault above `320 mA`).
- **Telemetry:** Sends 100 Hz spool feedback (`0xA5 0x01`) + 20 Hz extended status (`0xA5 0x05`) to the Master, and 20 Hz JSON telemetry to the VCP port.

---

## 3. Board Test Points: Do Not Mix Up `TP205/TP206` vs `TP304/TP305`!

There are **two completely separate UART connectors** on the DMC PCB ([`SlaveCard.pdf`](docs/WIRING_AND_CONNECTIONS.md)):

| Port Role | Test Points | MCU Pins & Peripheral | Used When |
|---|---|---|---|
| **PC GUI VCP** *(near ST-LINK SWD)* | `TP205` (`VCP_RX`), `TP206` (`VCP_TX`), `TP208`/`TP209` (`GND`) | `PC11` (`UART4_RX`), `PC10` (`UART4_TX`) | Connecting DMC **directly to PC** (`Direct Slave Bench (DMC)` mode) |
| **Master ↔ Slave Link** *(`MCC INTERFACE`)* | `TP304` (`UTX_CANH`), `TP305` (`URX_CANL`), `TP303` (`GND`) | `PB6` (`USART1_TX`), `PG10` (`USART1_RX`) | Connecting DMC to **`B-U585I-IOT02A`** or **EM04 Master PCB** |

---

## 4. Building & Flashing with ST-LINK

1. Open **STM32CubeIDE 1.18.1+**.
2. `File → Open Projects from File System...` → select `STM32_SLAVE_MOTOR_CONTROLLER`.
3. Build with **`Ctrl+B`** (`0 errors, 0 warnings`).
4. Wire ST-LINK (`TP201` `NRST`, `TP202` `SWDIO`, `TP203` `SWCLK`, `TP208` `GND`, `TP207` `+3.3V` if logic unpowered) and click **Run (`Ctrl+F11`)**.

---

## 5. Setup Option A: Standalone Direct Bench Testing (PC ↔ DMC Only)

Use this when you do **not** have any Master board connected yet:

1. Wire a **3.3 V USB-UART adapter** (or ST-LINK VCP TX/RX pins) to the **VCP header**:
   - Adapter **`TX`** → **`TP205`** (`VCP_RX` / `PC11`)
   - Adapter **`RX`** → **`TP206`** (`VCP_TX` / `PC10`)
   - Adapter **`GND`** → **`TP208` / `TP209`** (`GND`)
   *(If TX/RX looks swapped on your connector, set `#define DMC_VCP_SWAP_TXRX 1` in `Core/Inc/board_config.h` and rebuild.)*
2. Open **Prosthetic Telemetry Studio v1.4.6** → go to **Slave Motor (DMC)** tab.
3. Click **`Direct Slave Bench (PC→DMC)`**, select `115200 baud`, click **`Select USB Port & Connect`**, and choose your USB-TTL COM port.
4. Click **`Board Info`** (`GET_BOARD`) — you will immediately see JSON responses and live 20 Hz telemetry.

---

## 6. Setup Option B: Testing With `B-U585I-IOT02A` Master

Flash https://github.com/JithinSreenu/SMT_LMB_BU585_FM_WARE_V_2_0 onto `B-U585I-IOT02A`, then wire **3 wires**:
- DMC **`TP304`** (`UTX_CANH` / `PB6` TX) ───▶ `B-U585I-IOT02A` **`D0`** (`PD9` `USART3_RX`)
- DMC **`TP305`** (`URX_CANL` / `PG10` RX) ◀─── `B-U585I-IOT02A` **`D1`** (`PD8` `USART3_TX`)
- DMC **`TP303`** (`GND`) ───────────────── `B-U585I-IOT02A` **`GND`**

Connect `B-U585I-IOT02A` ST-LINK USB to PC, select **`Unified (Master + Slave)`** in Telemetry Studio, open **`Serial Monitor`** and click **`Ping Slave`** (`dmc ping`) to confirm `DMC PING PASS`, then click **`Mode Demo`** (`mode demo`) to cycle the motors automatically.

---

## 7. Setup Option C: Testing With EM04 Production Master (MCC)

- **Default UART (`DMC_MASTER_LINK_CAN = 0`):** EM04 Master `PD5` (`USART2_TX`) → DMC `PG10` (`TP305`), EM04 Master `PD6` (`USART2_RX`) ← DMC `PB6` (`TP304`), common `GND`.
- **Optional CAN (`DMC_MASTER_LINK_CAN = 1`):** `CANH ↔ CANH`, `CANL ↔ CANL`, `GND ↔ GND` (`500 kbps` `FDCAN1`, `PE1`/`PE3` transceiver active).

---

## 8. Using the Master Simulator & Motor Twin Visualizer (`Studio v1.4.6`)

Inside Telemetry Studio's **Slave Motor (DMC)** tab:
- **Master Data Simulator (No Master Needed):** Pick **Prosthetic Gait Cycle**, **Step**, **Sine**, **Ramp**, **Staircase**, or **Manual Sliders**, check **`Send to Real DMC USB`** (while connected in Direct Bench mode), and click **`▶ Start Master Sim`** to send real-time `SET_DUAL` commands to your DMC hardware—or uncheck it to simulate PID dynamics offline.
- **Motor & Damper Action Visualizer:** Live 60 FPS canvas showing Motor 1 (`PC6/7`) & Motor 2 (`PC8/9`) rotor spin direction (`FWD`/`REV`/`HOLD`/`FAULT`), `0–100%` rotary spool angle vs target tick, DRV8411A `IN1/IN2` PWM bars, and `IFB` currents. Switch to **`Drive Virtual Motor from Master Cmds`** to see motor actuation even if mechanical damper pots are disconnected on a bench.

---

## 9. Complete Slave CLI Command Reference (All 14 Commands)

Works directly on `TP205/TP206` (`UART4`) OR tunneled through the Master by prefixing **`dmc `**:

| Command | Action |
|---|---|
| `GET_BOARD` | Prints supply (`LDO`/`SMPS`), VCP port, swap flag, sensor mode, Master bus |
| `GET_CONFIG` | Dumps `pid1`, `pid2`, `poly1[0..5]`, `poly2[0..5]` JSON |
| `SET_CMD <1\|2> <pct>` | Sets Motor 1 or 2 target `%` silently (fast rate) |
| `SET_DUAL <c1> <c2>` | Sets both Motor 1 & Motor 2 target percentages (`0..100`) |
| `STANCE` / `SWING` / `SET_STATE <0\|1>` | Quick posture setpoints (`SWING = 0/0%`, `STANCE = 35/10%`) |
| `RUN` / `STOP` | Enables DRV8411A PWM or E-STOP Hi-Z coast |
| `CLEAR_FAULT` | Clears latched software / `nFAULT` fault bits |
| `SET_PID <1\|2> <kp> <ki> <kd>` | Updates PID gains live |
| `SET_LIMITS <1\|2> <kpL> <kiL> <kdL>` | Updates PID clamp limits live |
| `SET_POLY <1\|2> <a0>..<a5>` | Updates 5th-order polynomial coefficients |
| `SAVE_FLASH` | Saves current polynomial tables permanently to Flash (`0x080FE000`) |
| `LINK_UART` / `LINK_CAN` | Switches Master link dynamically between `USART1` and `FDCAN1` |

---

## 10. 5th-Order Polynomial Calibration & Dual PID Tuning

1. Connect in **Slave Motor (DMC)** tab and click **Read Config** (`GET_CONFIG`).
2. Adjust `Kp`, `Ki`, `Kd` and limit fields → click **Apply PID 1/2** (`SET_PID`) and observe step tracking in **Dual-Motor Tracking Oscilloscope**.
3. Update `a0..a5` polynomial terms for Damper 1 (`PA5`) or Damper 2 (`PA6`) → click **Update Poly 1/2** → click **Save Coeffs to DMC Flash** (`SAVE_FLASH`) to persist across power cycles.

---

## 11. Fault Protection (`nFAULT` / Overcurrent) & Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `DRV8411A Fault` shows `FAULT` (`nFAULT=1` / `STOP`) | `SYS_LIVE` unpowered (DRV8411A pulls `PG7` LOW) or `PA7`/`PB0` floating `> 1.28 V` | Power `SYS_LIVE` (`3.3–4.2 V`), tie unused `PA7`/`PB0` to `GND` on empty bench, click **Clear Fault** |
| No reply on `TP205`/`TP206` (`UART4`) | `VCP_TX`/`VCP_RX` reversed or `SYS_LIVE`/`+3.3V` off | Swap TX/RX wires OR set `#define DMC_VCP_SWAP_TXRX 1` in `Core/Inc/board_config.h` |
| Master (`B-U585I-IOT02A`) says `DMC PING FAIL` | Wired to `TP205/TP206` instead of `TP304/TP305`, or missing `GND` | Wire Master `D0/D1/GND` strictly to DMC **`TP304/TP305/TP303`** |
| `PG0`, `PG7`, or `PG10` doesn't respond | STM32U5 Port G needs `VDDIO2` | Already enabled in `main.c` (`HAL_PWREx_EnableVddIO2()` — keep it before `MX_GPIO_Init()`) |
