# System Architecture: EM04 Damper Motor Card (DMC)

Describes the hardware, firmware, and software architecture of the **EM04 Damper Motor Card (`STM32U585ZIT6Q`)** and its integration with the **EM04 Master Control Card (`STM32U585QII6`)** and **Slave Studio GUI**.

---

## 1. Block Diagram

```mermaid
graph TD
    subgraph Host_PC["Host PC"]
        GUI["Slave Motor Controller Studio<br/>(Electron EXE / WebSerial / Python)<br/>• Dual PID & Limits Tuner<br/>• 5th-Order Poly Editor<br/>• Motor Current & nFAULT Monitor<br/>• 6-Profile Master Simulator"]
    end

    subgraph Master_MCU["EM04 Master Control Card (STM32U585QII6)"]
        Master_Core["1 kHz Gait State Machine & Sensors"]
        Master_Link["USART2 (PD5-TX / PD6-RX)<br/>or FDCAN1 (PB8/PB9)"]
        Master_Core --> Master_Link
    end

    subgraph Slave_MCU["EM04 Damper Motor Card (STM32U585ZIT6Q)"]
        Slave_Link["USART1 (PB6-TX / PG10-RX)<br/>100 Hz CRC-16 Link (opt FDCAN1)"]
        Slave_VCP["UART4 VCP (PC10-TX / PC11-RX)<br/>20 Hz JSON Telemetry + Commands"]

        subgraph Firmware_Engine["160 MHz Cortex-M33 Core"]
            PolyEngine["5th-Order Poly Engine<br/>Horner's Rule + Flash 0x080FE000"]
            PID1["Motor 1 PID (1 kHz)"]
            PID2["Motor 2 PID (1 kHz)"]
            PWM_Gen["TIM3 4-Ch PWM (40 kHz)<br/>PC6/PC7 (M1), PC8/PC9 (M2)"]
            FaultMon["Overcurrent (>320 mA) &<br/>PG7 M12_NFAULT Guard"]
        end

        ADC_Module["ADC1 (12-bit, 4x Oversampled)<br/>PA5: DA1_IN | PA6: DA2_IN<br/>PB0: M1_IFB_FLT | PA7: M2_IFB_FLT"]
    end

    subgraph Actuators_Sensors["DRV8411A Drivers & Actuators"]
        Driver["Dual DRV8411A H-Bridges<br/>+ PA3 12V Charge Pump"]
        Motor1["Damper Motor 1 (M1)"]
        Motor2["Damper Motor 2 (M2)"]
        Sensor1["DA1 Sensor (PA5)"]
        Sensor2["DA2 Sensor (PA6)"]
    end

    GUI <== "UART4 VCP (115200 8N1)" ==> Slave_VCP
    Master_Link <== "115200 8N1 / CAN" ==> Slave_Link
    Slave_Link -->|Target 1 & 2| PID1
    Slave_Link -->|Target 1 & 2| PID2
    ADC_Module --> PolyEngine
    PolyEngine -->|f1| PID1
    PolyEngine -->|f2| PID2
    ADC_Module -->|i1/i2| FaultMon
    FaultMon -.->|Coast 0/0 on fault| PWM_Gen
    PID1 --> PWM_Gen
    PID2 --> PWM_Gen
    PWM_Gen --> Driver
    Driver --> Motor1
    Driver --> Motor2
    Sensor1 --> ADC_Module
    Sensor2 --> ADC_Module
```

---

## 2. Deterministic Timing Cadences

1. **1000 Hz (`1 ms`) Control Loop (`main.c`):**
   - Sample `PA5` (`DA1_IN`), `PA6` (`DA2_IN`), `PB0` (`M1_IFB_FLT`), `PA7` (`M2_IFB_FLT`) via `ADC_DUAL_ReadAndUpdate()`.
   - Evaluate 5th-order calibration polynomials (`POLY_Evaluate`).
   - Check software overcurrent (`> DMC_MOTOR_OVERCURRENT_MA`) and hardware `PG7` (`M12_NFAULT`). If faulted, coast all DRV8411A outputs (`IN1=IN2=0`) and reset PID integrators; otherwise compute `PID_Compute()` for M1 & M2 and update `TIM3 CH1..4`.
   - Check Master freshness timeout (`200 ms`).
2. **100 Hz (`10 ms`) Master Feedback (`slave_comm_master.c`):**
   - Sends 7-byte CRC-16 frame (`0xA5 0x01 0x02 ...`) over `USART1` (or `FDCAN1`).
3. **20 Hz (`50 ms`) PC GUI Stream (`slave_gui_comm.c`):**
   - Streams compact JSON (`c1/2`, `f1/2`, `a1/2`, `e1/2`, `kp/ki/kd`, `o1/2`, `i1/2`, `nfault`) over `UART4` VCP.
