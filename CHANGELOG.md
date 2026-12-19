# Changelog — STM32_SLAVE_MOTOR_CONTROLLER (EM04 DMC Firmware)

> **Hardware Target:** EM04 Custom PCB — Damper Motor Card (`STM32U585ZIT6Q`, LQFP144, 160 MHz)  
> **Repository:** https://github.com/JithinSreenu/Slave_Motor_Controller_V_0_1  
> **Author:** Jithin Sreenu  
> **Checking Ledger:** See [`CHECKING_LOG.md`](CHECKING_LOG.md) for the complete hardware, ELF symbol, and UART bring-up audit.

All notable changes to the EM04 Damper Motor Card (`DMC`) firmware are recorded in this file (local time `UTC+05:30`).

---

## [2026-12-19] — Dual Quadrature SIN/COS Support (`DA1`: `PA5+PA6`, `DA2`: `PB1+PC0`)

- **`Core/Inc/board_config.h`:** Clarified `DMC_SENSOR_MODE_SINCOS` documentation to match `SlaveCard.pdf` Page 4 resistor mux (`PA5/PA6` shared for `DA1.IN`/`DA2.IN` in single-ended mode or `DA1.SIN`/`DA1.COS` in SIN/COS mode; `PB1`/`PC0` for `DA2.SIN`/`DA2.COS`).
- **`Core/Src/adc_dual.c`:** When `DMC_SENSOR_MODE_SINCOS == 1`, added `sincos_to_percent()` using `vmid = ADC_VREF_V * 0.5f` (`1.25 V` @ `2.5 V` `VREFBUF`, `1.65 V` @ `3.3 V` `VREF+`) so **both** `spool1_angle` (`PA5+PA6`) and `spool2_angle` (`PB1+PC0`) compute `atan2f()`. Single-ended mode (`0`, default) unchanged.

---

## [2026-12-19] — Temporary `VREFBUF` `2.5 V` Workaround, `ADC1` Oversampling & Hardware Change Doc

- **Root Cause (`SlaveCard.pdf` Page 1):** Pin 31 (`VREF+` / `C220`) only has decoupling capacitors to `GND` (no `+3.3V_A` supply). With `VREFBUF` disabled, all `ADC1` channels saturated to `4095` (`825 mA` → tripped software `OC_M1+OC_M2`, `100%` position).
- **Changes:**
  - **`Core/Inc/board_config.h`:** Added switchable `DMC_USE_INTERNAL_VREFBUF` (`1` = temporary `2.5 V` internal `VREFBUF`, `0` = external `3.3 V` after hardware jumper) and `DMC_ADC_VREF_V`.
  - **`Core/Src/adc.c` & `Core/Src/adc_dual.c`:** Enabled `SYSCFG_VREFBUF_VOLTAGE_SCALE3` (`2.5 V`) when `DMC_USE_INTERNAL_VREFBUF == 1` (non-blocking timeout so it never hangs `Error_Handler()` if externally tied), raised `SamplingTime` to `68` cycles, bumped `SAMPLES_OVERSAMPLING` to `8×`, and switched to `DMC_ADC_VREF_V`.
  - **`Core/Src/slave_gui_comm.c`:** Added `"vref":"2.5V_INT"|"3.3V_EXT"` field to `GET_BOARD`.
  - **`docs/HARDWARE_CHANGES_REQUIRED.md`:** Documented permanent `VREF+ -> +3.3V_A` jumper wire, `0 Ω` checks, star ground, `220–330 Ω` UART damping resistor, and `ESP32` RC filters.

---

## [2026-12-17] — Fix `HAL_UART_STATE_BUSY_TX` Bitmask Bug Blocking All DMA TX

### Root Cause Resolved
- **Symptom:** Even after the `SysTick_Handler` fix allowed `STM32_SLAVE_MOTOR_CONTROLLER` `main()` to loop through lines `62–110`, **zero** UART DMA frames (`0x5A` Master telemetry on `USART1` and `20 Hz` JSON on `UART4` VCP) were transmitted — and GPDMA modes (`1_BareMetal_GPDMA` & `2_FreeRTOS_GPDMA`) in the test projects also printed nothing while blocking `0_BareMetal_IT` worked.
- **Root Cause (`Drivers/STM32U5xx_HAL_Driver/Inc/stm32u5xx_hal_uart.h:324-328`):**
  - `HAL_UART_STATE_READY = 0x20U` and `HAL_UART_STATE_BUSY_TX = 0x21U` share bit `0x20`.
  - Checking `HAL_UART_GetState(&huart) & HAL_UART_STATE_BUSY_TX` evaluates `0x20 & 0x21 = 0x20` (**always non-zero even when idle**), causing `master_comm_send_bytes()` and `GUI_COMM_SendTelemetry()` to skip every `HAL_UART_Transmit_DMA()` call.

### Changes & Verification
1. **`Core/Src/slave_comm_master.c` (`line 304`):** Changed `while (HAL_UART_GetState(&huart1) & HAL_UART_STATE_BUSY_TX)` to `while (huart1.gState != HAL_UART_STATE_READY)`.
2. **`Core/Src/slave_gui_comm.c` (`line 59`):** Changed `!(HAL_UART_GetState(&huart_vcp) & HAL_UART_STATE_BUSY_TX)` to `(huart_vcp.gState == HAL_UART_STATE_READY)`.
3. **Sibling Master Firmwares Fixed Identically:** Updated `STM32B-U585IIOTA02_IDEAL/Core/Src/slave_comm.c`, `STM32_MASTER_CONTROLLER/Core/Src/slave_comm.c` & `app_ble.c`, plus both `UART_TEST_*` repos.
4. **Build Verification:** `make -j8 all` (`Debug/`): **0 errors, 0 warnings** (`text=86161`, `data=500`, `bss=8652`).

---

## [2026-12-16] — Bare-Metal `SysTick_Handler` Fix, ELF & Schematic Bring-Up Audit

### Root Cause Resolved
- **Symptom:** Flashing `STM32_SLAVE_MOTOR_CONTROLLER` onto the EM04 DMC PCB succeeded, but neither direct `VCP` (`GET_BOARD`) nor Master ↔ Slave `USART1` (`dmc diag` / `dmc ping` from `B-U585I-IOT02A`) received any response (`OFFLINE`).
- **Root Cause (`Core/Src/stm32u5xx_it.c`):** Because the Slave project runs bare-metal (`main.c` `while(1)` loop) without compiling FreeRTOS `port.c`, `stm32u5xx_it.c` previously defined only `__attribute__((weak)) void vApplicationTickHook(void)` and **omitted `SysTick_Handler(void)`**. Symbol inspection (`arm-none-eabi-nm`) confirmed `SysTick_Handler` weakly resolved to `Default_Handler` (`0x08004d8c`, infinite loop), stalling the MCU **1 ms after `HAL_Init()`** inside `MX_GPIO_Init()` (`HAL_Delay(2)`).

### Changes
1. **`Core/Src/stm32u5xx_it.c`:** Replaced `vApplicationTickHook()` with strong `void SysTick_Handler(void) { HAL_IncTick(); }`.
2. **`CHECKING_LOG.md` (New):** Added complete engineering checking log covering ELF vector verification across Master (`MCC`), `B-U585I-IOT02A`, and Slave (`DMC`), power-tree/LDO-SMPS checks, `SlaveCard.pdf` resistor/net checks (`PB6/PG10 -> TP304/TP305`, `PC10/PC11 -> TP205/TP206`), and step-by-step bench isolation tests.
3. **`CHANGELOG.md` (New) & `README.md` / `docs/WIRING_AND_CONNECTIONS.md`:** Documented firmware history and clarified `PC10` (`UART4_TX`) → schematic net `VCP_RX` (`TP205`) and `PC11` (`UART4_RX`) → schematic net `VCP_TX` (`TP206`).

### Verification
- Built `Debug/STM32_SLAVE_MOTOR_CONTROLLER.elf` (`make -j8 all`): **0 errors, 0 warnings** (`text=86225`, `data=500`, `bss=8652`).
- `arm-none-eabi-nm -n Debug/STM32_SLAVE_MOTOR_CONTROLLER.elf` verified:
  - `08003e66 T SysTick_Handler` (no longer aliased to `08004d98 T Default_Handler`)
  - `08003ee4 T USART1_IRQHandler`, `08003ef8 T UART4_IRQHandler`, `08004ee8 W HAL_IncTick`.

---

## [2026-12-15] — Beginner-to-Engineer User Manual & Schematic Wiring Docs

### Changes
- Added [`USER_MANUAL.md`](USER_MANUAL.md) covering standalone USB-VCP bring-up, `B-U585I-IOT02A` / `EM04 MCC` integration, all 14 CLI commands, and Telemetry Studio `v1.4.6`.
- Updated [`README.md`](README.md) and [`docs/WIRING_AND_CONNECTIONS.md`](docs/WIRING_AND_CONNECTIONS.md) with `TP201..TP209`, `TP301..TP306`, cross-repo links, and corrected CAN standby/enable pin tables.

---

## [2026-12-13] — EM04 Prototype Schematic Pin Alignment & Feature Switches

### Changes
1. **`Core/Inc/board_config.h` & `Core/Src/gpio.c`:**
   - Updated power/op-amp/damper enables to EM04 prototype schematic: `5V_DA_EN = PH1`, `3.3V_DA_EN = PF13`, `OP_EN1 = PA3`, `OP_EN2 = PD10`, `DA1_EN = PG0`, `DA2_EN = PE9`.
   - Updated CAN transceiver standby/shutdown pins to `CAN_STB = PE1`, `CAN_SHDN = PE3`.
   - Retained `DMC_USE_SMPS_SUPPLY = 0` (`PWR_LDO_SUPPLY` safe default), `DMC_SENSOR_MODE_SINCOS = 0` (2× single-ended `PA5`/`PA6`), switchable `DMC_VCP_PORT` (`UART4` default on `PC10`/`PC11`), `DMC_VCP_SWAP_TXRX`, and `DMC_MASTER_LINK_CAN = 0` (`USART1` `PB6`/`PG10`).
2. **`Core/Src/adc_dual.c` & `Core/Inc/board_config.h`:** Confirmed `DA1_IN = PA5`, `DA2_IN = PA6`, `M1_IFB_FLT = PB0`, `M2_IFB_FLT = PA7`, plus optional SIN/COS `PB1`/`PC0`, with DRV8411A overcurrent trip at `> 320 mA`.

---

## [2026-12-05] — Initial EM04 DMC Slave Firmware Bring-Up

### Changes
- Configured STM32U585 (`160 MHz` PLL1 from 4 MHz MSI, `VDDA` + `VDDIO2` enabled for Port G).
- Implemented 1 kHz dual PID closed-loop motor control driving dual DRV8411A H-bridges via `TIM3` `PC6..PC9` @ 40 kHz (`M12_NFAULT = PG7`).
- Implemented 100 Hz (`0x5A` type `0x01`) + 20 Hz extended dual feedback (`0x5A` type `0x05`) + CLI tunnel (`0x10`) over `USART1` (`PB6`/`PG10`) or `FDCAN1` (`PB8`/`PB9`).
- Implemented 20 Hz JSON telemetry and 14 ASCII CLI commands (`SET_CMD`, `SET_DUAL`, `STANCE`, `SWING`, `SET_STATE`, `SET_PID`, `SET_LIMITS`, `SET_POLY`, `SAVE_FLASH`, `GET_CONFIG`, `CLEAR_FAULT`, `LINK_CAN`, `LINK_UART`, `GET_BOARD`, `STOP`, `RUN`) on `VCP UART`.
