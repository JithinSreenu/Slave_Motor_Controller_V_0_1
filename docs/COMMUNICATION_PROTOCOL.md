# Communication Protocol Specification — EM04 DMC

The EM04 Damper Motor Card (`DMC`) uses two independent communication buses:
1. **`MCC <-> DMC` Inter-Board Link (`USART1` `PB6/PG10` default, or `FDCAN1` `PB8/PB9`):** 115200-8N1 binary CRC-16/MODBUS protocol running at 100 Hz (GPDMA1 Ch0 TX / Ch1 RX).
2. **`DMC <-> PC Studio GUI` VCP Link (`UART4` `PC10/PC11` default, switchable to `USART3`/`USART2`):** 115200-8N1 JSON streaming (20 Hz) and ASCII commands (GPDMA1 Ch2 TX / Ch3 RX).

---

## 1. Master ↔ Slave Binary Protocol

### 1.1 Master -> Slave State Command (6 bytes)
`[0xA5] [0x02] [0x01] [STATE: 0=SWING, 1=STANCE] [CRC_L] [CRC_H]`  
Default target mapping (`slave_comm_master.c`): `STATE 0 -> (0%, 0%)`, `STATE 1 -> (35%, 10%)`.

### 1.2 Master -> Slave Dual Setpoint Command (9 bytes)
`[0xA5] [0x03] [0x04] [CMD1_L] [CMD1_H] [CMD2_L] [CMD2_H] [CRC_L] [CRC_H]`  
`CMD1`/`CMD2` are `int16_t` LE scaled `× 100` (`0..10000` -> `0.00%..100.00%`).

### 1.3 Slave -> Master Feedback Frame (7 bytes @ 100 Hz)
`[0xA5] [0x01] [0x02] [SPOOL1_L] [SPOOL1_H] [CRC_L] [CRC_H]` (`0..10000` -> `0.00%..100.00%`).

---

## 2. GUI JSON Telemetry Stream (`UART4` VCP, 20 Hz)

```json
{"c1":35.00,"c2":10.00,"f1":34.82,"f2":10.15,"a1":1480,"a2":620,"e1":0.18,"e2":-0.15,"kp1":12.00,"ki1":0.80,"kd1":0.30,"kp2":12.00,"ki2":0.80,"kd2":0.30,"o1":2.2,"o2":-1.8,"i1":85.0,"i2":42.3,"nfault":0}
```

- `i1`, `i2`: Motor 1 (`PB0`) & Motor 2 (`PA7`) phase currents in **mA** (`V_adc * 250.0f`).
- `nfault`: Bitmask (`0` = OK, `0x01` = DRV8411A `PG7` low, `0x02` = M1 overcurrent, `0x04` = M2 overcurrent).

---

## 3. ASCII GUI Commands (`UART4` VCP)

| Command | Action |
|---|---|
| `SET_CMD <1\|2> <pct>` / `SET_DUAL <c1> <c2>` | Set motor target angle(s) `%` |
| `STANCE` / `SWING` / `SET_STATE <0\|1>` | Switch discrete gait state |
| `SET_PID <1\|2> <kp> <ki> <kd>` | Update live PID gains |
| `SET_LIMITS <1\|2> <kp_l> <ki_l> <kd_l>` | Update live gain clamps |
| `SET_POLY <1\|2> <a0>..<a5>` / `SAVE_FLASH` | Update 5th-order polynomial or save to `0x080FE000` |
| `STOP` / `RUN` | Disable/enable motors & 12 V charge pump (`PA3`) |
| `CLEAR_FAULT` | Clear latched overcurrent / `nFAULT` state (if `PG7 == HIGH`) |
| `GET_CONFIG` / `GET_BOARD` | Print active PID/poly config or EM04 board switches |
