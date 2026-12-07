# Hardware Wiring & Pin Connections — EM04 Damper Motor Card (DMC)

> **Target MCU:** STM32U585ZIT6Q (LQFP144) on EM04 DMC PCB  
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
| Damper 2 SIN *(opt)* | `DA2_SIN_FLT`| **`PB1`** | `ADC1_IN16` | Analog In | Active if `DMC_SENSOR_MODE_SINCOS = 1` |
| Damper 2 COS *(opt)* | `DA2_COS_FLT`| **`PC0`** | `ADC1_IN1` | Analog In | Active if `DMC_SENSOR_MODE_SINCOS = 1` |
| GUI VCP TX | `VCP_TX` | **`PC10`** | `UART4_TX` (`AF8`) | Out | Switchable (`USART3` AF7 / `SWAP`) |
| GUI VCP RX | `VCP_RX` | **`PC11`** | `UART4_RX` (`AF8`) | In | Switchable (`USART3` AF7 / `SWAP`) |
| Master Link TX | `DMC_TX` | **`PB6`** | `USART1_TX` (`AF7`) | Out | Connects to MCC `PD6` (`USART2_RX`) |
| Master Link RX | `DMC_RX` | **`PG10`** | `USART1_RX` (`AF7`) | In | Connects to MCC `PD5` (`USART2_TX`, `VDDIO2` req.) |
| CAN RX / TX *(alt)* | `CAN_RX/TX` | **`PB8`/`PB9`** | `FDCAN1` (`AF9`) | I/O | Active if `DMC_MASTER_LINK_CAN = 1` |
| CAN STB / SHDN | `CAN_STB/SHDN`| **`PE0`/`PE2`** | GPIO Out | Out | `LOW` = active, `HIGH` = standby |
| Sensor/Pump Enables | `OP_EN1`, `DA1_EN`, `OP_EN2`, `DA2_EN`, `CP_EN`, `DMC_EN1` | **`PH1`, `PF13`, `PG0`, `PE7`, `PA3`, `PD10`** | GPIO Out (`HIGH`) | Out | Asserted at boot (`PA3` enables 12 V pump) |
| Inter-board GPIO | `MCC_GPIO`, `M_WKP` | **`PE4`, `PB15`** | GPIO In | In | Matches MCC `PH1` / `PB15` |

---

## 2. DRV8411A H-Bridge Drive Truth Table

| Effort Command (`-1000 .. +1000`) | `IN1` (`PC6` / `PC8`) | `IN2` (`PC7` / `PC9`) | DRV8411A Action |
|---|---|---|---|
| `effort > 0` | PWM (`0..4000`) | `0` (LOW) | Forward drive |
| `effort < 0` | `0` (LOW) | PWM (`0..4000`) | Reverse drive |
| `0` or Fault / Disabled | `0` (LOW) | `0` (LOW) | Outputs Hi-Z (coast / safe stop) |

> **STM32U5 Port G Rule:** `PG0` (`OP_EN2`), `PG7` (`M12_NFAULT`), and `PG10` (`USART1_RX`) sit on the **VDDIO2** power rail and stay dead unless `HAL_PWREx_EnableVddIO2()` runs before peripheral initialization (`Core/Src/stm32u5xx_hal_msp.c`).
