# Dual Independent PID Controller

This document describes the design, mathematical formulation, anti-windup protection, gain clamping, and tuning procedures for the dual independent PID loops running on the STM32U585 Slave Motor Controller.

---

## 1. Controller Architecture

The Slave MCU controls two separate motor actuators (Motor 1 and Motor 2). Each motor operates an independent feedback loop at **1000 Hz (1 ms timebase)**:

```mermaid
flowchart LR
    Target["Target Angle r(t)<br/>(from Master or GUI)"] --> Sum((+ -))
    Sensor["Calibrated Spool Angle y(t)<br/>(5th-Order Poly)"] -->| - | Sum
    
    Sum -->|"Error e(t)"| P_Block["Proportional (Kp)<br/>Clamped to Kp_limit"]
    Sum -->|"Error e(t)"| I_Block["Integral (Ki) + Anti-Windup<br/>Clamped to Ki_limit & I_max"]
    Sum -->|"Error e(t)"| D_Block["Derivative (Kd) + Filter<br/>Clamped to Kd_limit"]
    
    P_Block --> Add((+))
    I_Block --> Add
    D_Block --> Add
    
    Add --> OutputClamp["Effort Clamp<br/>[-1000 ... +1000]"]
    OutputClamp --> PWM_DIR["40 kHz PWM (PB4/PB5)<br/>+ Direction Bit (PC8/PC9)"]
```

---

## 2. Mathematical Equations

For each discrete control step $k$ at time $t_k$ with sampling interval $\Delta t = 1.0\,\text{ms}$:

### 1. Error Calculation
$$e(k) = r(k) - y(k)$$
* $r(k)$: Setpoint command angle ($0.00\% \dots 100.00\%$).
* $y(k)$: Current spool angle ($0.00\% \dots 100.00\%$) from 5th-order polynomial evaluation.

### 2. Proportional Term
$$P(k) = K_p \cdot e(k)$$
* Direct corrective response proportional to position error.

### 3. Integral Term with Anti-Windup
$$\tilde{I}(k) = I(k-1) + K_i \cdot e(k) \cdot \Delta t$$
$$I(k) = \operatorname{clamp}(\tilde{I}(k), -I_{\max}, +I_{\max})$$
* Eliminates steady-state error.
* **Anti-Windup**: When an actuator hits physical mechanical limits (spool end stops), the integrator accumulator is capped at $I_{\max}$ to prevent integrator windup and overshoot during direction reversals.

### 4. Derivative Term with Filtering
$$D_{\text{raw}}(k) = K_d \cdot \frac{e(k) - e(k-1)}{\Delta t}$$
$$D(k) = \alpha \cdot D_{\text{raw}}(k) + (1 - \alpha) \cdot D(k-1)$$
* Provides damping against rapid oscillations and velocity overshoot.
* A low-pass filter ($\alpha = 0.8$) prevents high-frequency ADC noise from causing motor chatter.

### 5. Total Output Effort
$$\tilde{u}(k) = P(k) + I(k) + D(k)$$
$$u(k) = \operatorname{clamp}(\tilde{u}(k), -1000.0, +1000.0)$$
* Output effort is scaled to $\pm 1000$ ($0.1\%$ duty cycle resolution):
  * **Sign of $u(k)$**: Sets the direction pin (`PC8` or `PC9`).
  * **Magnitude $|u(k)|$**: Sets the TIM3 PWM duty cycle ($0 \dots 3999$ counts at 40 kHz).

---

## 3. Dynamic Gain Limiting (Hardware Safety Clamps)

To protect gears, cables, and motor windings from damage caused by accidental entry of excessive gains in the GUI, the firmware enforces **gain clamping limits**:

| Parameter | Default Gain | Default Limit Clamp | Description |
|---|---|---|---|
| **$K_p$** | `12.0` | `100.0` | Maximum proportional gain |
| **$K_i$** | `0.8` | `50.0` | Maximum integral gain |
| **$K_d$** | `0.3` | `20.0` | Maximum derivative gain |

If a GUI user or script requests $K_p = 250.0$, the firmware automatically clamps it to $K_{p,\text{limit}} = 100.0$ and logs an alert in telemetry.

---

## 4. Step-by-Step Tuning Guide

1. **Initial State**:
   * Set $K_i = 0$, $K_d = 0$, and start with a low $K_p = 5.0$.
2. **Increase $K_p$**:
   * Use the **Step Response** motion profile in the GUI Master Simulator ($0\% \rightarrow 30\%$).
   * Gradually increase $K_p$ until the motor responds briskly to setpoint changes with minor oscillation.
3. **Add $K_d$ to Damp Oscillation**:
   * Increase $K_d$ in increments of $0.05 \dots 0.1$.
   * Notice the oscillation damp out and the motion become smooth and well-damped.
4. **Add $K_i$ to Remove Steady-State Error**:
   * Increase $K_i$ in increments of $0.1 \dots 0.5$ until the steady-state position error $e(t)$ reaches zero ($< 0.05\%$).
5. **Verify Stability**:
   * Switch the Master Simulator profile to **Prosthetic Gait** or **Sine Wave** ($1.0\,\text{Hz}$).
   * Verify that the spool feedback tracks the command smoothly with minimum error and zero motor heating or high-frequency buzzing.
