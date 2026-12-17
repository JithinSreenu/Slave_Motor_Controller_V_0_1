# Verification & Checking Log — EM04 Slave Motor Controller (`STM32_SLAVE_MOTOR_CONTROLLER`)

> **Date:** `2026-12-16` (`UTC+05:30`)  
> **Scope:** Root-cause investigation for *"Slave UI shows no data / Master reports Slave `OFFLINE` / no `GET_BOARD` reply"* across `B-U585I-IOT02A`, `EM04 DMC` (`SlaveCard.pdf`), and `EM04 MCC`.

---

## 1. Summary of Checks & Findings

| # | Subsystem Checked | Method / Source Inspected | Result | Action Taken |
|---|---|---|---|---|
| 1 | **Slave SysTick & Boot Vector (`STM32_SLAVE_MOTOR_CONTROLLER.elf`)** | `arm-none-eabi-nm -n Debug/STM32_SLAVE_MOTOR_CONTROLLER.elf`, `Core/Src/stm32u5xx_it.c`, `Core/Startup/startup_stm32u585aiixq.s` | **FAIL (Root Cause):** FreeRTOS is not compiled into Slave, yet `stm32u5xx_it.c` only defined `vApplicationTickHook()` with **no `SysTick_Handler`**. `08004d8c W SysTick_Handler == Default_Handler` trapped MCU `1 ms` after `HAL_Init()` inside `HAL_Delay(2)` (`gpio.c:83`). | Added `void SysTick_Handler(void) { HAL_IncTick(); }` in `stm32u5xx_it.c`; rebuilt (`SLAVE_MAKE_EXIT=0`) and verified **`08003e66 T SysTick_Handler`** vs `08004d98 T Default_Handler`. Pushed commit `d8e6521`. |
| 2 | **Master & Bench Master SysTick Vectors** | `arm-none-eabi-nm -n` on `STM32_MASTER_CONTROLLER.elf` and `STM32B-U585IIOTA02_IDEAL.elf` | **PASS:** Both use FreeRTOS `port.c` and have strong handlers (`08021014 T SysTick_Handler` on MCC; `080171c0 T SysTick_Handler` on `B-U585`). | None needed. |
| 3 | **Slave IRQ Vectors & Clocks** | `stm32u5xx_it.c`, `usart.c`, `gpdma.c`, `adc.c`, `tim.c`, `main.c` | **PASS:** `USART1_IRQHandler`, `UART4_IRQHandler`, `USART2/3_IRQHandler`, `FDCAN1_IT0_IRQHandler`, `GPDMA1_Channel0..3_IRQHandler` all implemented; `HAL_PWREx_EnableVddA()` & `HAL_PWREx_EnableVddIO2()` called before peripheral init; `160 MHz` PLL1 (`MSIRANGE_4`, `N=80, R=2`, `FLASH_LATENCY_4`). | None needed. |
| 4 | **Slave SMPS vs LDO (`L201`) Supply Config** | `board_config.h` (`DMC_USE_SMPS_SUPPLY=0`), `SlaveCard.pdf` p.1 (`L201 2.2 µH`), STM32U5 reference check | **PASS (Safe):** Running `PWR_LDO_SUPPLY` on STM32U5 with `L201` populated disables SMPS switching safely without inductor stress or boot lockup. Switching to `DMC_USE_SMPS_SUPPLY=1` is optional once `L201` power-up is verified. | Kept safe `PWR_LDO_SUPPLY` (`0`) default. |
| 5 | **Slave Power Tree (`SYS_LIVE`)** | `SlaveCard.pdf` Page 2 (*POWER TREE*) & Page 5 (*MCC INTERFACE*) | **HW Check Required:** `U101 (+3.3V)`, `U103 (+3.3VA)`, `U105 (+2.8V)`, `U102 (+5.0V)`, `U104 (+3.3V)` all draw from **`SYS_LIVE`**. ST-Link alone (`TP207`) may not supply `+3.3V` / `VDDA` unless `SYS_LIVE` is powered. | Documented in bench checklist (§3). |
| 6 | **Slave Master Link (`USART1`) Schematic Trace** | `SlaveCard.pdf` Page 1 (`U201` pins 125/135) & Page 5 (`D301`, `R301/R303/R305/R306`, `TP304/TP305`), STM32U5 `AF7` check | **PASS / HW Verify Resistors:** `PB6` (pin 135) → `R207 (0 Ω)` → `UART_TX` → **`R303 (0 Ω)`** → **`TP304 (UTX_CANH)`**. `PG10` (pin 125, `VDDIO2`) → `R212 (0 Ω)` → `UART_RX` → **`R306 (0 Ω)`** → **`TP305 (URX_CANL)`**. `CAN` resistors `R301/R305` = `NC`. Both `PB6` and `PG10` map to `GPIO_AF7_USART1`. | Verify `R303` & `R306` (`0 Ω`) are physically soldered on PCBA and `D1`/`D0` are crossed cleanly to `TP305`/`TP304`. |
| 7 | **Slave VCP UART (`UART4`) Net Naming** | `SlaveCard.pdf` Page 1 (`U201` pins 111/112, `TP205/TP206`, `D202`) | **NOTE (Net Polarity):** MCU `PC10` (`UART4_TX` on STM32, pin 111) → `R220 (0 Ω)` → net **`VCP_RX` (`TP205`)**; MCU `PC11` (`UART4_RX`, pin 112) → `R219 (0 Ω)` → net **`VCP_TX` (`TP206`)**. Names reflect external VCP dongle pins (`PC10` TX feeds host `VCP_RX`). | Documented in `WIRING_AND_CONNECTIONS.md` (`USB-UART RX -> TP205`, `USB-UART TX -> TP206`, or set `DMC_VCP_SWAP_TXRX=1` if crossed). |
| 8 | **`B-U585I-IOT02A` Master Link & Stream Gate** | `STM32B-U585IIOTA02_IDEAL` (`usart.c`, `slave_comm.c`, `app_freertos.c`, `main.c`), UM2839 (`CN13`/`CN2`) | **PASS / Operational Note:** `CN13` `D1 = PD8 (USART3_TX)`, `D0 = PD9 (USART3_RX)` @ `115200 8N1` (`STMod+ CN2` must remain empty). On boot `g_dmcStreamEnabled = 0`; GUI must send `dmc stream on` (in `Unified` mode) to forward `0xAA 0x57` packets to GUI. | Verify via Serial Monitor `dmc diag` + `dmc ping` + `dmc stream on`. |

| 9 | **HAL UART `BUSY_TX` DMA Gate Bug (All 5 Codebases)** | `stm32u5xx_hal_uart.h` (`READY=0x20`, `BUSY_TX=0x21`), `slave_comm_master.c:304`, `slave_gui_comm.c:59`, Master `slave_comm.c`, `app_ble.c` | **FAIL (Root Cause #2):** `(HAL_UART_GetState(&huart) & HAL_UART_STATE_BUSY_TX)` evaluates `(0x20 & 0x21) = 0x20` (always true when ready/idle!), silently dropping every `HAL_UART_Transmit_DMA` call while `while(1)` kept looping `main.c:62–110`. | Replaced with `huart.gState == HAL_UART_STATE_READY` / `!= HAL_UART_STATE_READY` across all 5 projects and rebuilt (`0` errors, `0` warnings). |

---

## 2. Build & ELF Verification Output (`2026-12-16`)

Command run after patching `Core/Src/stm32u5xx_it.c`:
```text
arm-none-eabi-size STM32_SLAVE_MOTOR_CONTROLLER.elf
   text    data     bss     dec     hex filename
  86225     500    8652   95377   17491 STM32_SLAVE_MOTOR_CONTROLLER.elf
```
Vector symbol check (`arm-none-eabi-nm -n STM32_SLAVE_MOTOR_CONTROLLER.elf`):
```text
08003e66 T SysTick_Handler
08003ee4 T USART1_IRQHandler
08003ef8 T UART4_IRQHandler
08004d98 T Default_Handler
08004ee8 W HAL_IncTick
```
*(Before this fix, `SysTick_Handler` was `08004d8c W SysTick_Handler` = `08004d8c T Default_Handler`.)*

---

## 3. Bench Bring-Up Verification Checklist (After Reflashing Slave)

1. **Power Check:** Supply `SYS_LIVE` (`3.0–4.2 V`) and verify `+3.3V` (`TP207` vs `TP208 GND`) reads `~3.30 V`.
2. **Master ↔ Slave Wiring (`B-U585I-IOT02A` ↔ EM04 DMC):**
   - `B-U585 CN13 D1 (PD8, TX)` ──▶ `DMC TP305 (URX_CANL / PG10, RX)`
   - `B-U585 CN13 D0 (PD9, RX)` ◀── `DMC TP304 (UTX_CANH / PB6, TX)`
   - `B-U585 GND` ═══ `DMC TP303` (or `TP208/TP209`) `GND`
   - Ensure `R303` (`0 Ω`) & `R306` (`0 Ω`) are populated on DMC PCB and nothing is plugged into `B-U585` `STMod+ CN2`.
3. **Verify Link from GUI Serial Monitor (`Unified` mode @ `115200` baud):**
   - Run **`dmc diag`** → verify `DMC Link: ONLINE` and `RX` increasing (`100 Hz`/`20 Hz` frames).
   - Run **`dmc ping`** → verify `DMC PING PASS` with JSON board response.
   - Run **`dmc stream on`** → confirm `0xAA 0x57` packets populate **Slave Motor (DMC)** tab.
   - Run **`mode demo`** → watch live simulated gait targets drive the Slave controller cleanly.
4. **Optional Standalone Direct VCP Check (`TP205`/`TP206` @ `115200` baud):**
   - With `DMC_VCP_SWAP_TXRX = 0`: wire `USB-UART RX -> TP205 (VCP_RX / PC10)` and `USB-UART TX -> TP206 (VCP_TX / PC11)` + `GND -> TP208`.
   - Open Studio in **`Direct Slave Bench (DMC)`** mode → connect COM port → observe `20 Hz` JSON telemetry lines and click `DMC Board Info` (`GET_BOARD`).
