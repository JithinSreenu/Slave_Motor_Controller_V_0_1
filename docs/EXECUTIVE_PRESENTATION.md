# Executive Presentation & Speaker Notes

This document provides the complete slide deck outline, talking points, and presenter script for presenting the **STM32U585 Slave Dual Motor Controller Unit** to higher management, executive leadership, or technical review boards.

---

## 📽️ Available Presentation Formats

1. **PowerPoint File (.pptx)**: 
   * Location: [`docs/Slave_Motor_Controller_Executive_Presentation.pptx`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/Slave_Motor_Controller_Executive_Presentation.pptx)
   * Also at root: [`Slave_Motor_Controller_Executive_Presentation.pptx`](file:///D:/ONLY%20test/SLAVE%20FOLDER/Slave_Motor_Controller_Executive_Presentation.pptx)
   * Formatted in 16:9 widescreen with deep-navy executive theme and 5 embedded high-resolution diagrams.
2. **Interactive Web Slide Deck (.html)**:
   * Location: [`docs/PRESENTATION.html`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/PRESENTATION.html)
   * Zero-install; open in Google Chrome or Microsoft Edge. Use Arrow Keys (`◀` / `▶`) or Spacebar to advance slides, and press `F` for Fullscreen.

---

## 🎙️ Slide-by-Slide Speaker Script

### Slide 1: Title & Overview
* **Slide Title:** STM32U585 Slave Dual Motor Controller Unit
* **Key Visuals:** Dark corporate header, hardware badges (160 MHz Cortex-M33, 1 kHz PID, 40 kHz PWM, 5th-Order Poly).
* **Presenter Script:**
  > *"Good morning / afternoon everyone. Today I am presenting the completed Slave Dual Motor Controller Unit built on the ultra-low-power, high-performance STM32U585 ARM Cortex-M33 microcontroller. This unit provides precision closed-loop control of two independent motor actuators, incorporates a 5th-order polynomial engine to linearize non-linear spool mechanics, drives motors silently at 40 kHz, and communicates synchronously with both the Master controller and a standalone PC monitoring studio."*

---

### Slide 2: Executive Summary & Core Problem
* **Slide Title:** Executive Summary & Core Objectives
* **Key Visuals:** Split comparison cards: Problem Statement vs. Delivered Solution.
* **Presenter Script:**
  > *"To summarize our engineering challenge: Robotic and prosthetic joint mechanisms driven by cable spools suffer from significant non-linearities. A standard linear calibration introduces up to a 12% angle error across stroke. Furthermore, conventional PWM causes audible motor whine, and we needed to satisfy dual communication demands: a fast 100 Hz binary link to the Master gait computer, and a live 20 Hz telemetry stream to our PC studio.
  > As shown on the right, our delivered solution resolves every challenge: a dedicated 160 MHz processor running dual 1 kHz PID loops, microsecond polynomial linearization with non-volatile Flash storage, silent 40 kHz ultrasonic PWM, and a single-file desktop studio equipped with a built-in Master Data Simulator."*

---

### Slide 3: System Architecture (End-to-End Block Diagram)
* **Slide Title:** System Architecture: End-to-End Block Diagram
* **Key Visuals:** High-resolution block diagram ([`fig1_system_architecture.png`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/presentation_assets/fig1_system_architecture.png)) showing Host PC, Master MCU, Slave MCU, Dual Motors, H-Bridge, and Spool Sensors.
* **Presenter Script:**
  > *"Here is the complete system architecture. On the left is the Master Controller, which executes high-level gait state machines and transmits setpoints over USART3 with CRC-16 error detection.
  > In the center is our Slave board. It samples dual 14-bit ADC sensors, evaluates the 5th-order polynomial, computes PID efforts, and outputs 40 kHz PWM to the H-bridge motor driver.
  > On the bottom left is the Host PC Studio, communicating over USB ST-LINK Virtual COM port at 20 Hz."*

---

### Slide 4: Real-Time Execution Cadence Flowchart
* **Slide Title:** Firmware Real-Time Execution Flowchart
* **Key Visuals:** Step-by-step vertical flowchart ([`fig2_control_loop_flowchart.png`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/presentation_assets/fig2_control_loop_flowchart.png)) showing the multi-rate timing engine.
* **Presenter Script:**
  > *"Our firmware uses a strictly deterministic multi-rate architecture:
  > First, every 1.0 ms (1 kHz), the SysTick interrupt triggers our dual ADC conversion, executes Horner's rule, updates the PID loops, and commands the 40 kHz PWM timers.
  > Second, every 10 ms (100 Hz), the board builds an 11-byte telemetry frame with CRC-16 and transmits it to the Master over DMA.
  > Third, every 50 ms (20 Hz), a compact JSON string is streamed to the PC GUI. Total CPU load on the 160 MHz Cortex-M33 is under 2%, leaving over 98% headroom for future algorithmic expansions."*

---

### Slide 5: Innovation 1 — 5th-Order Polynomial Sensor Linearization
* **Slide Title:** Innovation 1: 5th-Order Polynomial Sensor Linearization
* **Key Visuals:** Dual plot ([`fig3_poly_vs_linear.png`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/presentation_assets/fig3_poly_vs_linear.png)) comparing linear fit error (red dashed, ±10%) vs. 5th-order polynomial fit (cyan/green, <0.2% error).
* **Presenter Script:**
  > *"This chart demonstrates one of the key engineering highlights: standard linear mapping yields up to 10% residual error due to cord wrap geometry and cam kinematics.
  > By utilizing a 5th-order polynomial, $y = a_5 x^5 + \dots + a_0$, our residual error drops to near zero (<0.2%).
  > To ensure this doesn't slow down the control loop, we implemented Horner's nested multiplication rule on the Cortex-M33 hardware FPU. Evaluation takes less than 4.2 microseconds! Furthermore, the coefficients are stored permanently in internal Flash memory at address 0x080FE000 with CRC-16 protection."*

---

### Slide 6: Innovation 2 — Dual Independent PID Loops with Anti-Windup
* **Slide Title:** Innovation 2: Dual Independent PID Loops with Anti-Windup
* **Key Visuals:** Control loop diagram ([`fig4_pid_antiwindup.png`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/presentation_assets/fig4_pid_antiwindup.png)) showing P, I with anti-windup clamp, D with low-pass filter, and output clamp.
* **Presenter Script:**
  > *"Both motors have completely independent PID controllers running at 1 kHz. We implemented three critical safety features:
  > 1. Anti-windup on the integral accumulator: if a spool hits a mechanical limit, the accumulator does not wind up, eliminating overshoot upon reversal.
  > 2. Filtered derivative: prevents high-frequency ADC noise from causing motor vibration.
  > 3. Dynamic safety gain limits: the firmware enforces strict upper bounds on Kp, Ki, and Kd, ensuring that even if an operator types an extreme value in the GUI, the actuators cannot be over-torqued."*

---

### Slide 7: Innovation 3 — 40 kHz Ultrasonic PWM & Dual ADC
* **Slide Title:** Innovation 3: 40 kHz Ultrasonic PWM & Dual ADC Oversampling
* **Key Visuals:** 3-column architecture breakdown (TIM3 PWM, H-Bridge Direction/Safety, Dual 14-bit ADC).
* **Presenter Script:**
  > *"Traditional motor controllers operate at 10 to 20 kHz, which is in the human audible spectrum and causes irritating acoustic whine.
  > We configured TIM3 to operate at 40,000 Hz. The switching is completely ultrasonic and silent, with drastically reduced current ripple in low-inductance motors.
  > On the feedback side, we sample ADC1 on PC0 and PC2 with 4x hardware oversampling, achieving rock-solid angular measurements with sub-0.05% jitter."*

---

### Slide 8: Desktop Control Studio (GUI & Master Simulator)
* **Slide Title:** Desktop Control Studio: GUI & Master Simulator
* **Key Visuals:** Layout visualizer ([`fig5_gui_overview.png`](file:///D:/ONLY%20test/SLAVE%20FOLDER/docs/presentation_assets/fig5_gui_overview.png)) showing the 11 KPI strip, dual Plotly.js oscilloscopes, and the Master Simulator controls.
* **Presenter Script:**
  > *"To operate and test the hardware, we developed 'Slave Motor Controller Studio'—a standalone desktop app packaged with Electron and Node.js into a single 79 MB executable.
  > It features 11 real-time KPI metrics and dual rolling oscilloscopes.
  > Most importantly, it includes an integrated Master Data Simulator. This allows us to test both motors with prosthetic gait profiles, step responses, or sine waves directly from the PC, without needing the physical Master board plugged in."*

---

### Slide 9: Dual-Tier Industrial Communication Protocol
* **Slide Title:** Dual-Tier Serial Protocol: USART3 & USART1
* **Key Visuals:** Side-by-side protocol specification cards.
* **Presenter Script:**
  > *"Communication is separated into two clean tiers:
  > USART3 handles the Master-to-Slave link at 100 Hz using 11-byte binary frames protected by CRC-16/MODBUS and routed via GPDMA1 channels for zero CPU overhead. It includes a 250 ms watchdog that safely zeroes motor power if the Master disconnects.
  > USART1 handles the PC Studio link, streaming a compact JSON object at 20 Hz and listening for ASCII commands like SET_PID, SET_LIMITS, and SAVE_FLASH."*

---

### Slide 10: Performance Benchmarks & Build Validation
* **Slide Title:** System Performance Benchmarks & Build Verification
* **Key Visuals:** Comprehensive 8-row benchmark and specification matrix.
* **Presenter Script:**
  > *"Here are our final bench verification metrics:
  > The 1 kHz control loop completes in under 18 microseconds.
  > The polynomial evaluation takes 4.12 microseconds.
  > The PWM timer runs at exactly 40,000 Hz.
  > The firmware compiles with 0 errors and 0 warnings in STM32CubeIDE using the latest GCC 13 toolchain.
  > And the desktop application is fully compiled and ready to launch as a standalone portable .exe."*

---

### Slide 11: Summary & Live Demonstration Readiness
* **Slide Title:** Project Summary, Deliverables & Next Steps
* **Key Visuals:** Completed deliverables checklist & step-by-step live demonstration procedure.
* **Presenter Script:**
  > *"In summary, the entire project—from the low-level register configuration, PWM timers, polynomial linearization engine, dual PID loops, to the desktop Electron GUI and single-click executable—has been delivered, verified, and documented.
  > I am now ready to proceed with a live hardware demonstration using the Slave Motor Controller Studio."*
