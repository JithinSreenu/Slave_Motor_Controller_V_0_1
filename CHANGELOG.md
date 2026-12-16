# Changelog — STM32_SLAVE_MOTOR_CONTROLLER (EM04 DMC Firmware)

> **Hardware Target:** EM04 Custom PCB — Damper Motor Card (`STM32U585ZIT6Q`, LQFP144, 160 MHz)  
> **Repository:** https://github.com/JithinSreenu/Slave_Motor_Controller_V_0_1  
> **Author:** Jithin Sreenu  
> **Checking Ledger:** See [`CHECKING_LOG.md`](CHECKING_LOG.md) for the complete hardware, ELF symbol, and UART bring-up audit.

All notable changes to the EM04 Damper Motor Card (`DMC`) firmware are recorded in this file (local time `UTC+05:30`).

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
