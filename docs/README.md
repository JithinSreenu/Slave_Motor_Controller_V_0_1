# Complete Project Guide & Documentation Directory (EM04 Production)

> **Hardware:** EM04 Custom PCB (`STM32U585QII6` Master Control Card + `STM32U585ZIT6Q` Damper Motor Card)  
> **For editing firmware parameters:** see [../../CODE_EDIT_USER_MANUAL.md](../../CODE_EDIT_USER_MANUAL.md).

---

## 1. Plain-English Overview

A prosthetic leg requires coordinated sensing and actuation:

1. **Master Control Card (`MCC`, `STM32B-U585IIOTA02_IDEAL`) — "The Brain":**
   - Reads axial load (`PA7`), sagittal moment (`PA6`), HMC1512 dual-bridge knee angle (`PB0`/`PC4` + `PA4`/`PA5` DAC offsets), 6-axis `BMI323` IMU (`SPI2`), and `MAX17260` battery gauge (`I2C3`) at **1 kHz**.
   - Classifies the 6 clinical gait phases (`SWING`, `LOADING`, `MID-STANCE`, `TERMINAL-STANCE`, `PRE-SWING`, `STANCE`) and commands the Damper Motor Card over **`USART2` (`PD5`/`PD6`)** (or `FDCAN1`).
   - Streams telemetry to the PC Master Studio GUI at **100 Hz** over **USB Type-C CDC (`PA11`/`PA12`)** and **BLE (`STM32WB1MM`)**.

2. **Damper Motor Card (`DMC`, `STM32_SLAVE_MOTOR_CONTROLLER`) — "The Muscle / Actuators":**
   - Reads both damper angle sensors (`PA5` `DA1_IN`, `PA6` `DA2_IN`), linearizes them with 5th-order polynomials stored in Flash (`0x080FE000`), and monitors motor current feedback (`PB0` `M1_IFB_FLT`, `PA7` `M2_IFB_FLT`) + `PG7` `M12_NFAULT`.
   - Runs **two independent 1 kHz PID control loops** driving dual **DRV8411A** H-bridges at **40 kHz** on `TIM3` **`PC6..PC9`**.
   - Streams live **20 Hz JSON** telemetry (`c1/2`, `f1/2`, `a1/2`, `e1/2`, `o1/2`, `i1/2`, `nfault`) to the Slave Tuning GUI over **`UART4` VCP (`PC10`/`PC11`)**.

3. **PC Studio Applications:**
   - **Master Studio (`prosthetic-telemetry-electron Master GUI`):** 100 Hz real-time telemetry, thresholds, AES-256-GCM encryption, coefficient calibration, CLI terminal.
   - **Slave Studio (`SLAVE_CONTROLLER_GUI`):** 20 Hz PID tuning, 5th-order polynomial curve editor, 6 built-in motion profile generators (`Master Simulator`), motor current & `nFAULT` monitor.
