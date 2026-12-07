/******************************************************************************
 * @file    stm32u5xx_hal_msp.c
 * @brief   EM04 DMC Global HAL MSP Initialization (VDDA & VDDIO2 critical!)
 ******************************************************************************/
#include "main.h"

void HAL_MspInit(void)
{
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_RCC_SYSCFG_CLK_ENABLE();

  /* Critical STM32U5 power domains:
   * - VDDA needed for ADC1 (DA1/DA2 sensors and motor current feedback)
   * - VDDIO2 needed for Port G (PG0 OP_EN2, PG7 M12_NFAULT, PG10 USART1_RX) */
  HAL_PWREx_EnableVddA();
  HAL_PWREx_EnableVddIO2();

  /* Disable JTAG so PB3 (DA2_CLK) / PB4 (DA2_DATA) do not collide if used later */
  HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
}
