/******************************************************************************
 * @file    motor_driver.h
 * @brief   EM04 DMC Dual DRV8411A H-Bridge PWM Driver (TIM3 CH1..CH4 on PC6..PC9)
 ******************************************************************************/
#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MOTOR_PWM_MAX_TICKS     4000    /* 40 kHz PWM @ 160 MHz (PSC=0, ARR=3999) */
#define MOTOR_MAX_EFFORT        1000.0f /* Input range -1000.0f to +1000.0f       */

#define MOTOR_FAULT_NONE        0x00U
#define MOTOR_FAULT_NFAULT_PIN  0x01U   /* DRV8411A hardware M12_NFAULT (PG7 LOW) */
#define MOTOR_FAULT_OC_M1       0x02U   /* Software overcurrent on M1_IFB_FLT     */
#define MOTOR_FAULT_OC_M2       0x04U   /* Software overcurrent on M2_IFB_FLT     */

void     MOTOR_Init(void);
void     MOTOR_SetEffort(uint8_t motor_idx, float effort);
void     MOTOR_StopAll(void);
void     MOTOR_SetEnable(uint8_t enable);
uint8_t  MOTOR_IsEnabled(void);
uint16_t MOTOR_GetPwmDuty(uint8_t motor_idx);

/* Hardware & software fault handling */
uint8_t  MOTOR_IsFault(void);
uint8_t  MOTOR_GetFaultReason(void);
void     MOTOR_TripFault(uint8_t reason_mask);
void     MOTOR_ClearFault(void);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_DRIVER_H */
