# Hardware Wiring & Pin Connections — EM04 Damper Motor Card (DMC)

> **Target MCU:** `STM32U585ZIT6Q` (LQFP144) on EM04 DMC PCB (`SlaveCard.pdf`)  
> **Configuration File:** [`Core/Inc/board_config.h`](../Core/Inc/board_config.h)

---

## 1. Complete EM04 DMC Pinout Table

| Function | EM04 Net | MCU Pin | Peripheral / AF | Direction | Notes |
|---|---|---|---|---|---|
| Motor 1 H-Bridge IN1 | `M1_IN1` | **`PC6`** | `TIM3_CH1` (`AF2`) | Out | 40 kHz PWM (DRV8411A) |
| Motor 1 H-Bridge IN2 | `M1_IN2` | **`PC7`** | `TIM3_CH2` (`AF2`) | Out | 40 kHz PWM (DRV8411A) |
| Motor 2 H-Bridge IN1 | `M2_IN1` | **`PC8`** | `TIM3_CH3` (`AF2`) | Out | 40 kHz PWM (DRV8411A) |
| Motor 2 H-Bridge IN2 | `M2_IN2` | **`PC9`** | `TIM3_CH4` (`AF2`) | Out | 40 kHz PWM (DRV8411A) |
| Driver Fault | `M12_NFAULT` | **`PG7`** | GPIO Input Pull-Up | In | Active `LOW` (`VDDIO2` required) |
| Damper 1 Angle | `DA1_IN` | **`PA5`** | `ADC1_IN10` | Analog In | Single-ended analog (default) |
| Damper 2 Angle | `DA2_IN` | **`PA6`** | `ADC1_IN11` | Analog In | Single-ended analog (default) |
| Motor 1 Current | `M1_IFB_FLT` | **`PB0`** | `ADC1_IN15` | Analog In | DRV8411A `IPROPI` (`0.3 A = 1.2 V`) |
| Motor 2 Current | `M2_IFB_FLT` | **`PA7`** | `ADC1_IN12` | Analog In | DRV8411A `IPROPI` (`0.3 A = 1.2 V`) |
| Damper 2 SIN *(opt)* | `DA2_SIN_FLT` | **`PB1`** | `ADC1_IN16` | Analog In | Active if `DMC_SENSOR_MODE_SINCOS = 1` |
| Damper 2 COS *(opt)* | `DA2_COS_FLT` | **`PC0`** | `ADC1_IN1` | Analog In | Active if `DMC_SENSOR_MODE_SINCOS = 1` |
| GUI VCP TX | `VCP_RX` net (`UART4_TX`) | **`PC10`** | `UART4_TX` (`AF8`) | Out | `TP205` (`R220 = 0 Ω`; labeled `VCP_RX` for host RX, swappable via `DMC_VCP_SWAP_TXRX`) |
| GUI VCP RX | `VCP_TX` net (`UART4_RX`) | **`PC11`** | `UART4_RX` (`AF8`) | In | `TP206` (`R219 = 0 Ω`; labeled `VCP_TX` for host TX, swappable via `DMC_VCP_SWAP_TXRX`) |
| Master Link TX | `DMC_TX` | **`PB6`** | `USART1_TX` (`AF7`) | Out | Goes to **`TP304` (`UTX_CANH`)** via `R303 = 0 Ω` |
| Master Link RX | `DMC_RX` | **`PG10`** | `USART1_RX` (`AF7`) | In | Goes to **`TP305` (`URX_CANL`)** via `R306 = 0 Ω` (`VDDIO2` req.) |
| CAN RX / TX *(alt)* | `CAN_RX/TX` | **`PB8`/`PB9`** | `FDCAN1` (`AF9`) | I/O | Active if `DMC_MASTER_LINK_CAN = 1` |
| CAN STB / SHDN | `CAN_STB/SHDN` | **`PE1`/`PE3`** | GPIO Out | Out | `LOW` = active, `HIGH` = standby |
| Sensor/Pump Enables | `5V_DA_EN`, `3.3V_DA_EN`, `OP_EN1`, `OP_EN2`, `DA1_EN`, `DA2_EN` | **`PH1`, `PF13`, `PA3`, `PD10`, `PG0`, `PE9`** | GPIO Out (`HIGH`) | Out | Asserted at boot (`PH1` enables 5 V boost `U102`) |
| Inter-board GPIO | `MCC_GPIO`, `M_WKP` | **`PE4`, `PB15`** | GPIO In | In | Matches MCC `PH1` / `PB15` |

---

## 2. PCB Test Points & Connector Pinout (`SlaveCard.pdf`)

### 2.1 Debug / ST-LINK / PC VCP Header (`TP201–TP209` — Schematic Page 1)
| Test Point | Net | Function |
|---|---|---|
| **`TP201`** | `NRST` | MCU Reset |
| **`TP202`** | `SWDIO` | `PA13` SWD Data |
| **`TP203`** | `SWCLK` | `PA14` SWD Clock |
| **`TP204`** | `SWO` | `PB3` SWO Trace |
| **`TP205`** | `VCP_RX` (`PC10` `UART4_TX`) | MCU transmit (`UART4_TX`, wire to USB-TTL `RX`; swap via `DMC_VCP_SWAP_TXRX`) |
| **`TP206`** | `VCP_TX` (`PC11` `UART4_RX`) | MCU receive (`UART4_RX`, wire to USB-TTL `TX`; swap via `DMC_VCP_SWAP_TXRX`) |
| **`TP207`** | `+3.3V` | Regulated `3.3 V` logic rail |
| **`TP208` / `TP209`** | `GND` | Common ground |

### 2.2 Master Interface (`TP301–TP306` — Schematic Page 5 `MCC INTERFACE`)
| Test Point | Net | Function |
|---|---|---|
| **`TP301`** | `SYS_LIVE` | Battery / Main Power Rail (`3.0 – 4.2 V`) |
| **`TP302`** | `PGND` | Power Ground |
| **`TP303`** | `GND` | Logic Ground |
| **`TP304`** | `UTX_CANH` | **`PB6` `USART1_TX`** (`R303 = 0 Ω` fitted; `R301` CAN NC) |
| **`TP305`** | `URX_CANL` | **`PG10` `USART1_RX`** (`R306 = 0 Ω` fitted; `R305` CAN NC) |
| **`TP306`** | `MCC_GPIO` | `PE4` Inter-board GPIO |

---

## 3. Inter-Board Wiring Examples (`3.3 V` Logic)

| Slave DMC (`TP303..TP305`) | Signal | Connected To **B-U585I-IOT02A** | Connected To **EM04 Master (MCC)** |
|---|---|---|---|
| **`TP304`** (`UTX_CANH` / `PB6` TX) | ───▶ | Arduino **`D0`** (`PD9` `USART3_RX`) | **`PD6`** (`USART2_RX`) |
| **`TP305`** (`URX_CANL` / `PG10` RX) | ◀─── | Arduino **`D1`** (`PD8` `USART3_TX`) | **`PD5`** (`USART2_TX`) |
| **`TP303`** (`GND`) | ──── | Arduino **`GND`** | **`GND`** |

---

## 4. DRV8411A H-Bridge Drive Truth Table

| Effort Command (`-1000 .. +1000`) | `IN1` (`PC6` / `PC8`) | `IN2` (`PC7` / `PC9`) | DRV8411A Action |
|---|---|---|---|
| `effort > 0` | PWM (`0..4000`) | `0` (LOW) | Forward drive |
| `effort < 0` | `0` (LOW) | PWM (`0..4000`) | Reverse drive |
| `0` or Fault / Disabled | `0` (LOW) | `0` (LOW) | Outputs Hi-Z (coast / safe stop) |

> **STM32U5 Port G Rule:** `PG0` (`DA1_EN`), `PG7` (`M12_NFAULT`), and `PG10` (`USART1_RX`) sit on the **VDDIO2** power rail and stay dead unless `HAL_PWREx_EnableVddIO2()` runs before peripheral initialization (`Core/Src/main.c` & `Core/Src/stm32u5xx_hal_msp.c`).
