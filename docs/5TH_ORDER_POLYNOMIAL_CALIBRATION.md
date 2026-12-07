# 5th-Order Polynomial Sensor Calibration

This document describes the mathematical formulation, algorithmic implementation, and configuration procedure for the **5th-order polynomial sensor calibration engine** embedded in the STM32U585 Slave Motor Controller.

---

## 1. Problem Statement & Motivation

In mechanical motor spool assemblies and prosthetic/orthotic actuators:
1. **Cord Wrap Geometry**: As a cable or tendon wraps onto a circular or elliptical spool, the effective radius changes non-linearly with rotation angle ($r(\theta) \neq \text{const}$).
2. **Sensor Non-Linearity**: Hall-effect rotary sensors and potentiometer wipers experience angular distortion near the ends of their travel.
3. **Linkage Kinematics**: Four-bar mechanisms, cams, and bell-cranks introduce sinusoidal non-linearities between joint angle and spool rotation.

A standard linear calibration ($y = m \cdot x + c$) introduces severe errors (often exceeding $\pm 10\%$). A **5th-order polynomial** provides sufficient degrees of freedom to fit complex S-curves, cam profiles, and mechanical backlash curves with sub-$0.1\%$ residual error.

---

## 2. Mathematical Formulation

The transformation from raw ADC counts $x$ to calibrated spool angle $y$ is governed by:

$$y = a_5 x^5 + a_4 x^4 + a_3 x^3 + a_2 x^2 + a_1 x + a_0$$

Where:
* $x \in [0, 4095]$: Raw 14-bit ADC feedback from `PC0` (Spool 1) or `PC2` (Spool 2).
* $y \in [0.00, 100.00]$: Calibrated output angle or stroke percentage (clamped to $[y_{\min}, y_{\max}]$).
* $a_0, a_1, a_2, a_3, a_4, a_5$: Configurable floating-point polynomial coefficients.

---

## 3. Real-Time Evaluation: Horner's Method

Direct evaluation of $x^5$ requires 5 exponentiations and 6 multiplications, which introduces numerical instability and consumes significant CPU cycles. 

Instead, the firmware utilizes **Horner's Nested Multiplication Rule**:

$$y = (((((a_5 \cdot x + a_4) \cdot x + a_3) \cdot x + a_2) \cdot x + a_1) \cdot x + a_0$$

### Cortex-M33 Execution Profile
On the STM32U585 running at 160 MHz with the ARMv8-M single-precision hardware FPU:
* Total operations: **5 multiply-accumulates (MAC)** + **1 addition**.
* Execution time: **$< 4.2\,\mu\text{s}$** per channel.
* Run frequency: Evaluated inside the **1000 Hz (1 ms)** control loop.

```c
/* Horner's Rule in Core/Src/poly_sensor.c */
float POLY_Evaluate(uint8_t sensor_idx, float raw_adc)
{
    const Poly_Calib_t *c = &g_calib[sensor_idx];

    /* Input clamping */
    float x = raw_adc;
    if (x < c->x_min) x = c->x_min;
    if (x > c->x_max) x = c->x_max;

    /* Horner's Rule */
    float y = c->a[5];
    y = y * x + c->a[4];
    y = y * x + c->a[3];
    y = y * x + c->a[2];
    y = y * x + c->a[1];
    y = y * x + c->a[0];

    /* Output clamping */
    if (y < c->y_min) y = c->y_min;
    if (y > c->y_max) y = c->y_max;

    return y;
}
```

---

## 4. Flash Persistence Architecture

To ensure calibration data survives power cycles without requiring external EEPROM, coefficients are stored in dedicated internal STM32U5 Flash memory.

### Flash Storage Details
* **Flash Base Address**: `0x080FE000` (Page in Bank 1 upper flash region).
* **Magic Header**: `0x504F4C59` (`'POLY'`).
* **Integrity Validation**: CRC-16/MODBUS calculated across the calibration structure.
* **Programming Mode**: STM32U5 Quadword programming (128 bits / 16 bytes per write operation).

```c
typedef struct {
    float a[6];        /* a0, a1, a2, a3, a4, a5 */
    float x_min;       /* Raw ADC minimum clamp (typically 0) */
    float x_max;       /* Raw ADC maximum clamp (typically 4095) */
    float y_min;       /* Output angle minimum (typically 0.0%) */
    float y_max;       /* Output angle maximum (typically 100.0%) */
} Poly_Calib_t;

typedef struct {
    uint32_t     magic;      /* 0x504F4C59 */
    Poly_Calib_t calib[2];   /* Sensor 1 & Sensor 2 */
    uint16_t     crc;        /* CRC-16 of calib struct */
    uint16_t     reserved;
} Poly_FlashConfig_t;
```

---

## 5. Calibration Procedure via GUI

1. Open **Slave Motor Controller Studio**.
2. Navigate to the **5th-Order Polynomial Sensor Calibration** section.
3. Select **Sensor 1 (Spool 1)** or **Sensor 2 (Spool 2)**.
4. Manually or mechanically move the spool to known reference angles (e.g., $0^\circ, 20^\circ, 40^\circ, 60^\circ, 80^\circ, 100^\circ$ or $0\%, 25\%, 50\%, 75\%, 100\%$).
5. Note the raw ADC count at each position.
6. Enter the polynomial coefficients (or use the curve visualizer sliders to fit the curve to your data points).
7. Click **"Burn Calibration to Flash"**.
8. Verify that on reboot, the GUI shows `Flash Calib: Valid` and the calibrated angle tracks the mechanical spool position accurately.
