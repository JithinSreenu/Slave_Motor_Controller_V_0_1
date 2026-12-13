/******************************************************************************
 * @file    gpio.c
 * @author  Jithin Sreenu
 * @brief   EM04 DMC GPIO Initialization:
 *            - Enables 5V/3.3V sensor rails (PH1 5V_DA_EN, PF13 3.3V_DA_EN)
 *            - Enables sensor & IPROPI op-amps (PA3 OP_EN1, PD10 OP_EN2)
 *            - Enables Damper 1 & 2 power headers (PG0 DA1_EN, PE9 DA2_EN)
 *            - Configures M12_NFAULT (PG7 input w/ pull-up)
 *            - Configures CAN transceiver control (PE1 CAN_STB, PE3 CAN_SHDN)
 ******************************************************************************/
#include "gpio.h"

void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWREx_EnableVddIO2();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();

  /* Enable sensor rails (5V_DA_EN, 3.3V_DA_EN), op-amps (OP_EN1/2), and DA1/2 */
  HAL_GPIO_WritePin(DA_5V_EN_GPIO_Port,  DA_5V_EN_Pin,  GPIO_PIN_SET);
  HAL_GPIO_WritePin(DA_3V3_EN_GPIO_Port, DA_3V3_EN_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(OP_EN1_GPIO_Port,    OP_EN1_Pin,    GPIO_PIN_SET);
  HAL_GPIO_WritePin(OP_EN2_GPIO_Port,    OP_EN2_Pin,    GPIO_PIN_SET);
  HAL_GPIO_WritePin(DA1_EN_GPIO_Port,    DA1_EN_Pin,    GPIO_PIN_SET);
  HAL_GPIO_WritePin(DA2_EN_GPIO_Port,    DA2_EN_Pin,    GPIO_PIN_SET);

  /* TCAN334 CAN transceiver standby/shutdown */
#if DMC_MASTER_LINK_CAN
  HAL_GPIO_WritePin(CAN_STB_GPIO_Port,  CAN_STB_Pin,  GPIO_PIN_RESET);
  HAL_GPIO_WritePin(CAN_SHDN_GPIO_Port, CAN_SHDN_Pin, GPIO_PIN_RESET);
#else
  HAL_GPIO_WritePin(CAN_STB_GPIO_Port,  CAN_STB_Pin,  GPIO_PIN_SET);
  HAL_GPIO_WritePin(CAN_SHDN_GPIO_Port, CAN_SHDN_Pin, GPIO_PIN_SET);
#endif

  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  GPIO_InitStruct.Pin = DA_5V_EN_Pin;
  HAL_GPIO_Init(DA_5V_EN_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = DA_3V3_EN_Pin;
  HAL_GPIO_Init(DA_3V3_EN_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = OP_EN1_Pin;
  HAL_GPIO_Init(OP_EN1_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = OP_EN2_Pin;
  HAL_GPIO_Init(OP_EN2_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = DA1_EN_Pin;
  HAL_GPIO_Init(DA1_EN_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = DA2_EN_Pin | CAN_STB_Pin | CAN_SHDN_Pin;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* M12_NFAULT (PG7, active LOW open-drain from both DRV8411A chips) */
  GPIO_InitStruct.Pin  = M12_NFAULT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(M12_NFAULT_GPIO_Port, &GPIO_InitStruct);

  /* Inter-board MCC_GPIO (PE4) & M_WKP (PB15) as safe inputs */
  GPIO_InitStruct.Pin  = MCC_GPIO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(MCC_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin  = M_WKP_Pin;
  HAL_GPIO_Init(M_WKP_GPIO_Port, &GPIO_InitStruct);

  HAL_Delay(2); /* Allow sensor LDOs & charge pump to settle */
}

void DMC_SetChargePump(uint8_t enable)
{
  HAL_GPIO_WritePin(DA_5V_EN_GPIO_Port, DA_5V_EN_Pin, enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
