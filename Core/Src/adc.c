/******************************************************************************
 * @file    adc.c
 * @brief   EM04 DMC ADC1 Initialization & MSP Config:
 *            PA5 = ADC1_IN10 (DA1_IN)
 *            PA6 = ADC1_IN11 (DA2_IN)
 *            PB0 = ADC1_IN15 (M1_IFB_FLT)
 *            PA7 = ADC1_IN12 (M2_IFB_FLT)
 *            Optional SIN/COS mode (DMC_SENSOR_MODE_SINCOS):
 *              PB1 = ADC1_IN16 (DA2_SIN_FLT), PC0 = ADC1_IN1 (DA2_COS_FLT)
 ******************************************************************************/
#include "adc.h"

ADC_HandleTypeDef hadc1;

void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  __HAL_RCC_ADC12_CLK_ENABLE();

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.LeftBitShift = ADC_LEFTBITSHIFT_NONE;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }

  /* Default Rank 1: PA5 = ADC1_IN10 (DA1_IN) */
  sConfig.Channel = ADC_CHANNEL_10;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_68CYCLES;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  if (hadc->Instance == ADC1)
  {
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWREx_EnableVddA();
#if DMC_USE_INTERNAL_VREFBUF
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_VREF_CLK_ENABLE();
    HAL_SYSCFG_VREFBUF_VoltageScalingConfig(SYSCFG_VREFBUF_VOLTAGE_SCALE3); /* 2.5 V on STM32U5 */
    HAL_SYSCFG_VREFBUF_HighImpedanceConfig(SYSCFG_VREFBUF_HIGH_IMPEDANCE_DISABLE);
    (void)HAL_SYSCFG_EnableVREFBUF(); /* Do not trap Error_Handler() if external VREF+ is fitted */
#endif

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADCDAC;
    PeriphClkInit.AdcDacClockSelection = RCC_ADCDACCLKSOURCE_MSIK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* PA5 (DA1_IN), PA6 (DA2_IN), PA7 (M2_IFB_FLT) */
    GPIO_InitStruct.Pin  = DA1_IN_Pin | DA2_IN_Pin | M2_IFB_FLT_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* PB0 (M1_IFB_FLT) [+ PB1 DA2_SIN_FLT if enabled] */
#if DMC_SENSOR_MODE_SINCOS
    GPIO_InitStruct.Pin  = M1_IFB_FLT_Pin | DA2_SIN_FLT_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = DA2_COS_FLT_Pin;
    HAL_GPIO_Init(DA2_COS_FLT_GPIO_Port, &GPIO_InitStruct);
#else
    GPIO_InitStruct.Pin  = M1_IFB_FLT_Pin;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1)
  {
    __HAL_RCC_ADC12_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOA, DA1_IN_Pin | DA2_IN_Pin | M2_IFB_FLT_Pin);
#if DMC_SENSOR_MODE_SINCOS
    HAL_GPIO_DeInit(GPIOB, M1_IFB_FLT_Pin | DA2_SIN_FLT_Pin);
    HAL_GPIO_DeInit(DA2_COS_FLT_GPIO_Port, DA2_COS_FLT_Pin);
#else
    HAL_GPIO_DeInit(GPIOB, M1_IFB_FLT_Pin);
#endif
  }
}
