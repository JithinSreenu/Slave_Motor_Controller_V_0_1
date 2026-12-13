/******************************************************************************
 * @file    motor_driver.c
 * @brief   EM04 DMC Dual DRV8411A H-Bridge PWM Driver Implementation:
 *            Motor 1: M1_IN1 = PC6 (TIM3_CH1), M1_IN2 = PC7 (TIM3_CH2)
 *            Motor 2: M2_IN1 = PC8 (TIM3_CH3), M2_IN2 = PC9 (TIM3_CH4)
 *            Fault  : PG7 (M12_NFAULT, active LOW)
 *          DRV8411A Truth Table (IN1/IN2 direct PWM, slow/fast decay):
 *            Effort >= 0 : IN1 = duty, IN2 = 0 (forward)
 *            Effort <  0 : IN1 = 0, IN2 = duty (reverse)
 *            Stop / Fault: IN1 = 0, IN2 = 0 (Hi-Z / coast)
 ******************************************************************************/
#include "motor_driver.h"
#include "main.h"
#include <math.h>

extern TIM_HandleTypeDef htim3;

static uint8_t  g_motors_enabled = 1;
static uint8_t  g_fault_latched  = MOTOR_FAULT_NONE;
static uint16_t g_pwm_duty[2]    = {0, 0};

void MOTOR_Init(void)
{
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

  MOTOR_StopAll();
}

uint8_t MOTOR_IsFault(void)
{
  if (HAL_GPIO_ReadPin(M12_NFAULT_GPIO_Port, M12_NFAULT_Pin) == GPIO_PIN_RESET)
  {
    g_fault_latched |= MOTOR_FAULT_NFAULT_PIN;
    MOTOR_StopAll();
  }
  return (g_fault_latched != MOTOR_FAULT_NONE) ? 1U : 0U;
}

uint8_t MOTOR_GetFaultReason(void)
{
  (void)MOTOR_IsFault();
  return g_fault_latched;
}

void MOTOR_TripFault(uint8_t reason_mask)
{
  g_fault_latched |= reason_mask;
  MOTOR_StopAll();
}

void MOTOR_ClearFault(void)
{
  if (HAL_GPIO_ReadPin(M12_NFAULT_GPIO_Port, M12_NFAULT_Pin) == GPIO_PIN_SET)
  {
    g_fault_latched = MOTOR_FAULT_NONE;
  }
  else
  {
    /* Hardware nFAULT still asserted LOW — clear only SW bits */
    g_fault_latched = MOTOR_FAULT_NFAULT_PIN;
  }
}

/* [EDIT GUIDE] DRV8411A Motor Drive (`effort` range: -1000.0 .. +1000.0):
 * - Positive effort drives IN1 with PWM (CH1/CH3), IN2 = 0.
 * - Negative effort drives IN2 with PWM (CH2/CH4), IN1 = 0.
 * - Faults (PG7 M12_NFAULT LOW or SW overcurrent) force IN1=IN2=0 until MOTOR_ClearFault(). */
void MOTOR_SetEffort(uint8_t motor_idx, float effort)
{
  if (motor_idx >= 2)
    return;

  if (!g_motors_enabled || MOTOR_IsFault())
  {
    MOTOR_StopAll();
    return;
  }

  if (effort > MOTOR_MAX_EFFORT)  effort = MOTOR_MAX_EFFORT;
  if (effort < -MOTOR_MAX_EFFORT) effort = -MOTOR_MAX_EFFORT;

  float mag = fabsf(effort);
  uint32_t ticks = (uint32_t)((mag / MOTOR_MAX_EFFORT) * MOTOR_PWM_MAX_TICKS);
  if (ticks > MOTOR_PWM_MAX_TICKS)
    ticks = MOTOR_PWM_MAX_TICKS;

  if (motor_idx == 0)
  {
    if (effort >= 0.0f)
    {
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ticks);
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);
    }
    else
    {
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, ticks);
    }
    g_pwm_duty[0] = (uint16_t)ticks;
  }
  else
  {
    if (effort >= 0.0f)
    {
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, ticks);
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0U);
    }
    else
    {
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U);
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, ticks);
    }
    g_pwm_duty[1] = (uint16_t)ticks;
  }
}

void MOTOR_StopAll(void)
{
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, 0U);
  g_pwm_duty[0] = 0U;
  g_pwm_duty[1] = 0U;
}

void MOTOR_SetEnable(uint8_t enable)
{
  g_motors_enabled = enable ? 1U : 0U;
  /* Note: DRV8411A uses an internal charge pump and coasts when IN1=IN2=0;
   * do not turn off sensor/5V rails when motors are stopped via GUI. */
  if (!g_motors_enabled)
  {
    MOTOR_StopAll();
  }
}

uint8_t MOTOR_IsEnabled(void)
{
  return g_motors_enabled;
}

uint16_t MOTOR_GetPwmDuty(uint8_t motor_idx)
{
  if (motor_idx >= 2)
    return 0U;
  return g_pwm_duty[motor_idx];
}
