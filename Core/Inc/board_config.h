/******************************************************************************
 * @file    board_config.h
 * @brief   EM04 Damper Motor Card (DMC) Hardware & Feature Configuration
 *          Target: STM32U585ZIT6Q (LQFP144) / STM32U585xx
 ******************************************************************************/
#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

/* ========================================================================== */
/* 1. Power Supply Mode (User Config / L201 LDO vs SMPS)                      */
/*    0 = PWR_LDO_SUPPLY  (Default — safe without verifying SMPS BOM)         */
/*    1 = PWR_SMPS_SUPPLY (Use when L201 SMPS inductor is populated)          */
/* ========================================================================== */
/* [EDIT GUIDE] Slave EM04 Hardware & Feature Switches — edit here & rebuild.
 * Toggle LDO/SMPS, analog vs SIN/COS sensors, GUI VCP port/swap, CAN vs UART,
 * and overcurrent threshold cleanly. See CODE_EDIT_USER_MANUAL.md. */

#define DMC_USE_SMPS_SUPPLY         0

/* ========================================================================== */
/* 1b. ADC Voltage Reference (SlaveCard.pdf Page 1: Pin 31 VREF+ Check)       */
/*     1 = Enable STM32U5 internal VREFBUF @ 2.5 V (temporary SW workaround   */
/*         when Pin 31 VREF+ / C220 only has caps to GND and is floating).    */
/*     0 = External VREF+ tied to +3.3V_A (set to 0 AFTER adding jumper wire  */
/*         from Pin 31 VREF+ / C220 to +3.3V_A / C204 — see docs/HARDWARE_    */
/*         CHANGES_REQUIRED.md!).                                             */
/*     SAFETY: Measure Pin 31 (VREF+) vs GND before flashing with 1 — do NOT  */
/*     enable internal VREFBUF if Pin 31 is externally connected to 3.3 V!    */
/* ========================================================================== */
#ifndef DMC_USE_INTERNAL_VREFBUF
#define DMC_USE_INTERNAL_VREFBUF    1
#endif
#define DMC_ADC_VREF_V              (DMC_USE_INTERNAL_VREFBUF ? 2.5f : 3.3f)

/* ========================================================================== */
/* 2. Damper Angle Sensor Mode (Switchable — SlaveCard.pdf Page 4)            */
/*    0 = 2x Single-ended analog sensors: PA5 (DA1.IN), PA6 (DA2.IN) [Default]*/
/*    1 = 2x Quadrature SIN/COS mode (2 SIN + 2 COS = 4 ADC pins):            */
/*          Damper 1: PA5 (DA1.SIN) + PA6 (DA1.COS) via atan2f()              */
/*          Damper 2: PB1 (DA2.SIN) + PC0 (DA2.COS) via atan2f()              */
/* ========================================================================== */
#ifndef DMC_SENSOR_MODE_SINCOS
#define DMC_SENSOR_MODE_SINCOS      0
#endif

/* ========================================================================== */
/* 3. PC GUI / VCP Serial Port Selection (Switchable for PC10/PC11)           */
/*    1 = UART4  (PC10 TX, PC11 RX, AF8) [Default]                            */
/*    2 = USART3 (PC10 TX, PC11 RX, AF7) [Alt on same PC10/PC11 pins]         */
/*    3 = USART2 (PD5  TX, PD6  RX, AF7) [Alt VCP pins]                       */
/* ========================================================================== */
#define DMC_VCP_PORT_UART4          1
#define DMC_VCP_PORT_USART3         2
#define DMC_VCP_PORT_USART2         3

#ifndef DMC_VCP_PORT
#define DMC_VCP_PORT                DMC_VCP_PORT_UART4
#endif

/* Set to 1 if schematic swapped VCP_RX/VCP_TX on PC10/PC11 (uses UART CR2 SWAP) */
#define DMC_VCP_SWAP_TXRX           0

/* ========================================================================== */
/* 4. DMC <-> MCC Inter-Board Link Selection                                  */
/*    0 = USART1 (PB6 TX, PG10 RX, AF7) [Default: R701/R704 0-ohm fitted]     */
/*    1 = FDCAN1 (PB8 RX, PB9 TX, AF9 via TCAN334GDCNR)                       */
/* ========================================================================== */
#define DMC_MASTER_LINK_CAN         0

/* ========================================================================== */
/* 5. Motor Current Protection (DRV8411A IPROPI -> M1_IFB_FLT / M2_IFB_FLT)   */
/*    EM04 spec: 0.3 A max continuous -> 1.2 V at ADC (I_mA = V * 250.0f)     */
/* ========================================================================== */
#define DMC_MOTOR_CURRENT_SCALE_MA_V  250.0f
#define DMC_MOTOR_OVERCURRENT_MA      320.0f

/* ========================================================================== */
/* 6. DMC Pin Definitions (Verified against STM32U585ZITxQ.xml / EM04 spec)   */
/* ========================================================================== */

/* Sensor, Op-Amp, and Boost/LDO Power Enables (DMC Prototype Page 1-4) */
#define DA_5V_EN_GPIO_Port          GPIOH
#define DA_5V_EN_Pin                GPIO_PIN_1      /* PH1: 5V_DA_EN (U102)   */
#define DA_3V3_EN_GPIO_Port         GPIOF
#define DA_3V3_EN_Pin               GPIO_PIN_13     /* PF13: 3.3V_DA_EN (U104)*/
#define OP_EN1_GPIO_Port            GPIOA
#define OP_EN1_Pin                  GPIO_PIN_3      /* PA3: Damper op-amp U403*/
#define OP_EN2_GPIO_Port            GPIOD
#define OP_EN2_Pin                  GPIO_PIN_10     /* PD10: IPROPI opamp U501*/
#define DA1_EN_GPIO_Port            GPIOG
#define DA1_EN_Pin                  GPIO_PIN_0      /* PG0: Damper 1 enable   */
#define DA2_EN_GPIO_Port            GPIOE
#define DA2_EN_Pin                  GPIO_PIN_9      /* PE9: Damper 2 enable   */
/* Legacy macro aliases for compatibility */
#define CP_EN_GPIO_Port             DA_5V_EN_GPIO_Port
#define CP_EN_Pin                   DA_5V_EN_Pin
#define DMC_EN1_GPIO_Port           OP_EN2_GPIO_Port
#define DMC_EN1_Pin                 OP_EN2_Pin

/* Dual DRV8411A H-Bridge PWM (TIM3 CH1..CH4 @ 40 kHz) + Shared Fault */
#define M1_IN1_GPIO_Port            GPIOC
#define M1_IN1_Pin                  GPIO_PIN_6      /* PC6: TIM3_CH1 (AF2)    */
#define M1_IN2_GPIO_Port            GPIOC
#define M1_IN2_Pin                  GPIO_PIN_7      /* PC7: TIM3_CH2 (AF2)    */
#define M2_IN1_GPIO_Port            GPIOC
#define M2_IN1_Pin                  GPIO_PIN_8      /* PC8: TIM3_CH3 (AF2)    */
#define M2_IN2_GPIO_Port            GPIOC
#define M2_IN2_Pin                  GPIO_PIN_9      /* PC9: TIM3_CH4 (AF2)    */
#define M12_NFAULT_GPIO_Port        GPIOG
#define M12_NFAULT_Pin              GPIO_PIN_7      /* PG7: nFAULT active LOW */

/* ADC1 Analog Inputs */
#define DA1_IN_GPIO_Port            GPIOA
#define DA1_IN_Pin                  GPIO_PIN_5      /* PA5: ADC1_IN10         */
#define DA2_IN_GPIO_Port            GPIOA
#define DA2_IN_Pin                  GPIO_PIN_6      /* PA6: ADC1_IN11         */
#define M1_IFB_FLT_GPIO_Port        GPIOB
#define M1_IFB_FLT_Pin              GPIO_PIN_0      /* PB0: ADC1_IN15         */
#define M2_IFB_FLT_GPIO_Port        GPIOA
#define M2_IFB_FLT_Pin              GPIO_PIN_7      /* PA7: ADC1_IN12         */
#define DA2_SIN_FLT_GPIO_Port       GPIOB
#define DA2_SIN_FLT_Pin             GPIO_PIN_1      /* PB1: ADC1_IN16 (opt)   */
#define DA2_COS_FLT_GPIO_Port       GPIOC
#define DA2_COS_FLT_Pin             GPIO_PIN_0      /* PC0: ADC1_IN1  (opt)   */

/* MCC Inter-Board Link (USART1 default / FDCAN1 alt) */
#define MCC_UART_TX_GPIO_Port       GPIOB
#define MCC_UART_TX_Pin             GPIO_PIN_6      /* PB6: USART1_TX (AF7)   */
#define MCC_UART_RX_GPIO_Port       GPIOG
#define MCC_UART_RX_Pin             GPIO_PIN_10     /* PG10: USART1_RX (AF7)  */
#define DMC_CAN_RX_GPIO_Port        GPIOB
#define DMC_CAN_RX_Pin              GPIO_PIN_8      /* PB8: FDCAN1_RX (AF9)   */
#define DMC_CAN_TX_GPIO_Port        GPIOB
#define DMC_CAN_TX_Pin              GPIO_PIN_9      /* PB9: FDCAN1_TX (AF9)   */
#define CAN_STB_GPIO_Port           GPIOE
#define CAN_STB_Pin                 GPIO_PIN_1      /* PE1: TCAN334 STB       */
#define CAN_SHDN_GPIO_Port          GPIOE
#define CAN_SHDN_Pin                GPIO_PIN_3      /* PE3: TCAN334 SHDN      */
#define MCC_GPIO_Port               GPIOE
#define MCC_GPIO_Pin                GPIO_PIN_4      /* PE4: Inter-board GPIO  */
#define M_WKP_GPIO_Port             GPIOB
#define M_WKP_Pin                   GPIO_PIN_15     /* PB15: Wakeup input     */

/* GUI VCP Link (PC10/PC11 UART4 or USART3, alt PD5/PD6 USART2) */
#define VCP_UART_PORT               GPIOC
#define VCP_PC10_Pin                GPIO_PIN_10
#define VCP_PC11_Pin                GPIO_PIN_11
#define VCP_USART2_PORT             GPIOD
#define VCP_PD5_Pin                 GPIO_PIN_5
#define VCP_PD6_Pin                 GPIO_PIN_6

#endif /* __BOARD_CONFIG_H__ */
