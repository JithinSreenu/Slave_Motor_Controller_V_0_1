# Demo Setup & Bench Testing Guide — EM04 DMC

Step-by-step instructions to build, flash, bench-test, and tune the **EM04 Damper Motor Card (`STM32U585ZIT6Q`)** using **Slave Motor Controller Studio**.

---

## 1. Prerequisites
- **Hardware:** EM04 DMC PCB (`STM32U585ZIT6Q`) powered safely, ST-LINK/V3 SWD programmer, and USB-UART adapter connected to VCP **`PC10/PC11` (`UART4`, 115200-8N1)**. *(Optionally EM04 MCC PCB connected via `PD5/PD6` <-> `PG10/PB6` or `FDCAN1`.)*
- **Software:** STM32CubeIDE (`1.18+`), plus [Slave Motor Controller Studio](../SLAVE_CONTROLLER_GUI/src/index.html) (or `SLAVE_CONTROLLER_GUI/slave_gui.py`).

---

## 2. Building & Flashing in STM32CubeIDE
1. In STM32CubeIDE, click **File -> Open Projects from File System...**
2. Select **`D:\PROJECTS\Prosthetic Limb Production level\STM32_SLAVE_MOTOR_CONTROLLER`** -> **Finish**.
3. Click **Build Project (`Ctrl+B`)** and confirm **`0 errors, 0 warnings`**. *(Compiler temp files are routed automatically to `.build_tmp` on `D:` via `.settings/org.eclipse.cdt.core.prefs`.)*
4. Flash via SWD (**Run -> Debug / Run**).

---

## 3. Standalone Bench Verification (No Master Board Needed)
1. Connect USB-UART to `PC10/PC11` (`UART4`, 115200 baud) and click **Connect USB Serial** in **Slave Motor Controller Studio**.
2. Confirm 20 Hz telemetry (`ONLINE (100Hz)`), live `Raw ADC 1` (`PA5`), `Raw ADC 2` (`PA6`), `M1/M2 Current` (`mA`), and `DRV8411A Fault` (`OK (0)`).
3. Send `GET_BOARD` in the terminal to verify active EM04 switches (`LDO`/`SMPS`, `UART4(PC10/11)`, `ANALOG(PA5/PA6)`, `USART1(PB6/PG10)`).
   - *If you see no RX or TX garbled characters:* flip `#define DMC_VCP_SWAP_TXRX 1` in `Core/Inc/board_config.h` and rebuild.
4. Enable **Send to Real MCU Hardware** in **Master Data Simulator**, pick **Manual** or **Prosthetic Gait Cycle**, and confirm smooth tracking on `PC6..PC9` and zero overcurrent (`< 300 mA`).
5. If a fault trips (`nfault != 0`), remove the stall/overload and click **Clear Fault** (or send `CLEAR_FAULT`).

---

## 4. Integration with EM04 Master Control Card (MCC)
- **USART Link (Default):** Wire **DMC `PB6` (`USART1_TX`) -> MCC `PD6` (`USART2_RX`)**, **DMC `PG10` (`USART1_RX`) <- MCC `PD5` (`USART2_TX`)**, and common `GND`.
- **CAN Link (Optional):** Set `MCC_DMC_LINK_CAN = 1` on MCC and `DMC_MASTER_LINK_CAN = 1` on DMC, and connect `CANH`/`CANL` via the TCAN334 transceivers.
- Run `slave` on MCC Master CLI and confirm `valid=YES` and live `valve` updates.
