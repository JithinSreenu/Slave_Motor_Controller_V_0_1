/******************************************************************************
 * @file    main.c
 * @brief   EM04 DMC Slave Motor Controller Unit Main Entry Point
 * @details Dual DRV8411A PID Controller (TIM3 PC6..PC9 @ 40 kHz),
 *          Dual 5th-Order Polynomial Sensors (PA5/PA6),
 *          Current Protection (PB0/PA7 + PG7 M12_NFAULT),
 *          USART1 (PB6/PG10) / FDCAN1 Master Link, UART4 (PC10/PC11) VCP GUI.
 ******************************************************************************/
#include "main.h"
#include "adc.h"
#include "gpdma.h"
#include "usart.h"
#include "gpio.h"
#include "tim.h"
#include "poly_sensor.h"
#include "motor_pid.h"
#include "motor_driver.h"
#include "slave_comm_master.h"
#include "slave_gui_comm.h"
#include "adc_dual.h"

PID_Controller_t g_pid1;
PID_Controller_t g_pid2;

void SystemClock_Config(void);
static void SystemPower_Config(void);

int main(void)
{
    HAL_Init();
    SystemPower_Config();
    SystemClock_Config();

    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWREx_EnableVddA();
    HAL_PWREx_EnableVddIO2();

    MX_GPIO_Init();
    MX_GPDMA1_Init();
    MX_ADC1_Init();
    MX_TIM3_Init();
    MX_VCP_UART_Init();

    POLY_Init();
    ADC_DUAL_Init();

    /* [EDIT GUIDE] Default PID tunings: PID_Init(&pid, Kp, Ki, Kd, KpMax, KiMax, KdMax, OutMin, OutMax).
     * Can also be updated live without reflashing via GUI `SET_PID` / `SET_LIMITS`. */
    PID_Init(&g_pid1, 12.0f, 0.8f, 0.3f, 100.0f, 50.0f, 20.0f, -1000.0f, 1000.0f);
    PID_Init(&g_pid2, 12.0f, 0.8f, 0.3f, 100.0f, 50.0f, 20.0f, -1000.0f, 1000.0f);

    MOTOR_Init();
    MASTER_COMM_Init();
    GUI_COMM_Init();

    uint32_t last_control_tick   = HAL_GetTick();
    uint32_t last_telemetry_tick = HAL_GetTick();
    uint32_t last_gui_tick       = HAL_GetTick();

    while (1)
    {
        uint32_t now = HAL_GetTick();

        MASTER_COMM_Service();

        /* 1. High-Speed Control Loop (1 kHz) */
        if (now != last_control_tick)
        {
            float dt = (float)(now - last_control_tick) / 1000.0f;
            last_control_tick = now;
            if (dt <= 0.0f || dt > 0.1f) dt = 0.001f;

            ADC_DUAL_ReadAndUpdate();

            /* Software overcurrent protection (EM04: > 320 mA on IPROPI) */
            if (g_sensors.m1_current_mA > DMC_MOTOR_OVERCURRENT_MA) {
                MOTOR_TripFault(MOTOR_FAULT_OC_M1);
            }
            if (g_sensors.m2_current_mA > DMC_MOTOR_OVERCURRENT_MA) {
                MOTOR_TripFault(MOTOR_FAULT_OC_M2);
            }

            if (MOTOR_IsFault()) {
                MOTOR_StopAll();
                PID_Reset(&g_pid1);
                PID_Reset(&g_pid2);
            } else {
                float effort1 = PID_Compute(&g_pid1, g_master_comm.target_angle1, g_sensors.spool1_angle, dt);
                float effort2 = PID_Compute(&g_pid2, g_master_comm.target_angle2, g_sensors.spool2_angle, dt);
                MOTOR_SetEffort(0, effort1);
                MOTOR_SetEffort(1, effort2);
            }

            MASTER_COMM_CheckFreshness();
        }

        /* 2. Master Feedback (100 Hz) */
        if (now - last_telemetry_tick >= 10)
        {
            last_telemetry_tick = now;

            uint16_t spool1_scaled = (uint16_t)(g_sensors.spool1_angle * 100.0f);
            uint16_t spool2_scaled = (uint16_t)(g_sensors.spool2_angle * 100.0f);

            MASTER_COMM_SendFeedback(spool1_scaled, spool2_scaled,
                                     g_sensors.raw_adc1, g_sensors.raw_adc2);
        }

        /* 3. Tuning GUI Telemetry Stream (20 Hz) */
        if (now - last_gui_tick >= 50)
        {
            last_gui_tick = now;

            GUI_COMM_SendTelemetry(g_master_comm.target_angle1,
                                   g_master_comm.target_angle2,
                                   g_sensors.spool1_angle,
                                   g_sensors.spool2_angle,
                                   g_sensors.raw_adc1,
                                   g_sensors.raw_adc2,
                                   &g_pid1,
                                   &g_pid2);

            MASTER_COMM_SendExtStatus(g_master_comm.target_angle1,
                                      g_master_comm.target_angle2,
                                      g_sensors.spool1_angle,
                                      g_sensors.spool2_angle,
                                      g_sensors.m1_current_mA,
                                      g_sensors.m2_current_mA,
                                      MOTOR_GetFaultReason(),
                                      MOTOR_IsEnabled());
        }
    }
}

static void SystemPower_Config(void)
{
#if DMC_USE_SMPS_SUPPLY
    if (HAL_PWREx_ConfigSupply(PWR_SMPS_SUPPLY) != HAL_OK)
#else
    if (HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY) != HAL_OK)
#endif
    {
        Error_Handler();
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI | RCC_OSCILLATORTYPE_MSIK;
    RCC_OscInitStruct.MSIState = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_4;
    RCC_OscInitStruct.MSIKState = RCC_MSIK_ON;
    RCC_OscInitStruct.MSIKClockRange = RCC_MSIKRANGE_4;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLMBOOST = RCC_PLLMBOOST_DIV1;
    RCC_OscInitStruct.PLL.PLLM = 1;
    RCC_OscInitStruct.PLL.PLLN = 80;
    RCC_OscInitStruct.PLL.PLLP = 2;
    RCC_OscInitStruct.PLL.PLLQ = 2;
    RCC_OscInitStruct.PLL.PLLR = 2;
    RCC_OscInitStruct.PLL.PLLRGE = RCC_PLLVCIRANGE_0;
    RCC_OscInitStruct.PLL.PLLFRACN = 0;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2
                                | RCC_CLOCKTYPE_PCLK3;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}

void Error_Handler(void)
{
    __disable_irq();
    MOTOR_StopAll();
    while (1)
    {
    }
}
