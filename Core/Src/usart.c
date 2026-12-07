/******************************************************************************
 * @file    usart.c
 * @author  Jithin Sreenu
 * @brief   EM04 DMC USART/UART & GPDMA Configuration
 *            - USART1    (PB6 TX / PG10 RX, AF7): MCC Master link (Ch0/Ch1)
 *            - VCP UART  (switchable UART4/USART3 PC10/11 or USART2 PD5/6) (Ch2/Ch3)
 ******************************************************************************/
#include "usart.h"

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart_vcp;

DMA_HandleTypeDef  handle_GPDMA1_Channel0;
DMA_HandleTypeDef  handle_GPDMA1_Channel1;
DMA_HandleTypeDef  handle_GPDMA1_Channel2;
DMA_HandleTypeDef  handle_GPDMA1_Channel3;

static void dma_init_ch(DMA_HandleTypeDef *hdma, DMA_Channel_TypeDef *inst,
                        uint32_t req, uint32_t dir)
{
  hdma->Instance                 = inst;
  hdma->Init.Request             = req;
  hdma->Init.BlkHWRequest        = DMA_BREQ_SINGLE_BURST;
  hdma->Init.Direction           = dir;
  hdma->Init.SrcInc              = (dir == DMA_MEMORY_TO_PERIPH) ? DMA_SINC_INCREMENTED : DMA_SINC_FIXED;
  hdma->Init.DestInc             = (dir == DMA_MEMORY_TO_PERIPH) ? DMA_DINC_FIXED       : DMA_DINC_INCREMENTED;
  hdma->Init.SrcDataWidth        = DMA_SRC_DATAWIDTH_BYTE;
  hdma->Init.DestDataWidth       = DMA_DEST_DATAWIDTH_BYTE;
  hdma->Init.SrcBurstLength      = 1;
  hdma->Init.DestBurstLength     = 1;
  hdma->Init.TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0 | DMA_DEST_ALLOCATED_PORT0;
  hdma->Init.TransferEventMode   = DMA_TCEM_BLOCK_TRANSFER;
  hdma->Init.Mode                = DMA_NORMAL;
  hdma->Init.Priority            = DMA_LOW_PRIORITY_LOW_WEIGHT;
  if (HAL_DMA_Init(hdma) != HAL_OK)
    Error_Handler();
}

void MX_USART1_UART_Init(void)
{
  huart1.Instance                    = USART1;
  huart1.Init.BaudRate               = 115200;
  huart1.Init.WordLength             = UART_WORDLENGTH_8B;
  huart1.Init.StopBits               = UART_STOPBITS_1;
  huart1.Init.Parity                 = UART_PARITY_NONE;
  huart1.Init.Mode                   = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl              = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling           = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling         = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler         = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK) Error_Handler();
}

void MX_VCP_UART_Init(void)
{
#if DMC_VCP_PORT == DMC_VCP_PORT_UART4
  huart_vcp.Instance = UART4;
#elif DMC_VCP_PORT == DMC_VCP_PORT_USART3
  huart_vcp.Instance = USART3;
#else
  huart_vcp.Instance = USART2;
#endif
  huart_vcp.Init.BaudRate       = 115200;
  huart_vcp.Init.WordLength     = UART_WORDLENGTH_8B;
  huart_vcp.Init.StopBits       = UART_STOPBITS_1;
  huart_vcp.Init.Parity         = UART_PARITY_NONE;
  huart_vcp.Init.Mode           = UART_MODE_TX_RX;
  huart_vcp.Init.HwFlowCtl      = UART_HWCONTROL_NONE;
  huart_vcp.Init.OverSampling   = UART_OVERSAMPLING_16;
  huart_vcp.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart_vcp.Init.ClockPrescaler = UART_PRESCALER_DIV1;

#if DMC_VCP_SWAP_TXRX
  huart_vcp.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_SWAP_INIT;
  huart_vcp.AdvancedInit.Swap           = UART_ADVFEATURE_SWAP_ENABLE;
#else
  huart_vcp.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
#endif

  if (HAL_UART_Init(&huart_vcp) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_SetTxFifoThreshold(&huart_vcp, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_SetRxFifoThreshold(&huart_vcp, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) Error_Handler();
  if (HAL_UARTEx_DisableFifoMode(&huart_vcp) != HAL_OK) Error_Handler();
}

void HAL_UART_MspInit(UART_HandleTypeDef *uartHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  if (uartHandle->Instance == USART1)
  {
    /* USART1: MCC Master link (PB6 TX, PG10 RX - PG10 needs VDDIO2) */
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWREx_EnableVddIO2();

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK2;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPDMA1_CLK_ENABLE();

    GPIO_InitStruct.Pin       = MCC_UART_TX_Pin;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(MCC_UART_TX_GPIO_Port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = MCC_UART_RX_Pin;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(MCC_UART_RX_GPIO_Port, &GPIO_InitStruct);

    dma_init_ch(&handle_GPDMA1_Channel0, GPDMA1_Channel0, GPDMA1_REQUEST_USART1_TX, DMA_MEMORY_TO_PERIPH);
    __HAL_LINKDMA(uartHandle, hdmatx, handle_GPDMA1_Channel0);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel0, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    dma_init_ch(&handle_GPDMA1_Channel1, GPDMA1_Channel1, GPDMA1_REQUEST_USART1_RX, DMA_PERIPH_TO_MEMORY);
    __HAL_LINKDMA(uartHandle, hdmarx, handle_GPDMA1_Channel1);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel1, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel0_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel1_IRQn);
  }
  else if (uartHandle->Instance == UART4 || uartHandle->Instance == USART3)
  {
    uint32_t tx_req = (uartHandle->Instance == UART4) ? GPDMA1_REQUEST_UART4_TX : GPDMA1_REQUEST_USART3_TX;
    uint32_t rx_req = (uartHandle->Instance == UART4) ? GPDMA1_REQUEST_UART4_RX : GPDMA1_REQUEST_USART3_RX;
    uint8_t  af     = (uartHandle->Instance == UART4) ? GPIO_AF8_UART4          : GPIO_AF7_USART3;
    IRQn_Type irqn  = (uartHandle->Instance == UART4) ? UART4_IRQn              : USART3_IRQn;

    if (uartHandle->Instance == UART4)
    {
      PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_UART4;
      PeriphClkInit.Uart4ClockSelection  = RCC_UART4CLKSOURCE_PCLK1;
      if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();
      __HAL_RCC_UART4_CLK_ENABLE();
    }
    else
    {
      PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART3;
      PeriphClkInit.Usart3ClockSelection = RCC_USART3CLKSOURCE_PCLK1;
      if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();
      __HAL_RCC_USART3_CLK_ENABLE();
    }

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPDMA1_CLK_ENABLE();

    GPIO_InitStruct.Pin       = VCP_PC10_Pin | VCP_PC11_Pin;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = af;
    HAL_GPIO_Init(VCP_UART_PORT, &GPIO_InitStruct);

    dma_init_ch(&handle_GPDMA1_Channel2, GPDMA1_Channel2, tx_req, DMA_MEMORY_TO_PERIPH);
    __HAL_LINKDMA(uartHandle, hdmatx, handle_GPDMA1_Channel2);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel2, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    dma_init_ch(&handle_GPDMA1_Channel3, GPDMA1_Channel3, rx_req, DMA_PERIPH_TO_MEMORY);
    __HAL_LINKDMA(uartHandle, hdmarx, handle_GPDMA1_Channel3);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel3, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(irqn, 5, 0);
    HAL_NVIC_EnableIRQ(irqn);
    HAL_NVIC_SetPriority(GPDMA1_Channel2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel3_IRQn);
  }
  else if (uartHandle->Instance == USART2)
  {
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART2;
    PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();

    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPDMA1_CLK_ENABLE();

    GPIO_InitStruct.Pin       = VCP_PD5_Pin | VCP_PD6_Pin;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(VCP_USART2_PORT, &GPIO_InitStruct);

    dma_init_ch(&handle_GPDMA1_Channel2, GPDMA1_Channel2, GPDMA1_REQUEST_USART2_TX, DMA_MEMORY_TO_PERIPH);
    __HAL_LINKDMA(uartHandle, hdmatx, handle_GPDMA1_Channel2);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel2, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    dma_init_ch(&handle_GPDMA1_Channel3, GPDMA1_Channel3, GPDMA1_REQUEST_USART2_RX, DMA_PERIPH_TO_MEMORY);
    __HAL_LINKDMA(uartHandle, hdmarx, handle_GPDMA1_Channel3);
    if (HAL_DMA_ConfigChannelAttributes(&handle_GPDMA1_Channel3, DMA_CHANNEL_NPRIV) != HAL_OK) Error_Handler();

    HAL_NVIC_SetPriority(USART2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel3_IRQn);
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef *uartHandle)
{
  if (uartHandle->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_DISABLE();
    HAL_GPIO_DeInit(MCC_UART_TX_GPIO_Port, MCC_UART_TX_Pin);
    HAL_GPIO_DeInit(MCC_UART_RX_GPIO_Port, MCC_UART_RX_Pin);
    if (uartHandle->hdmatx) HAL_DMA_DeInit(uartHandle->hdmatx);
    if (uartHandle->hdmarx) HAL_DMA_DeInit(uartHandle->hdmarx);
    HAL_NVIC_DisableIRQ(USART1_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel0_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel1_IRQn);
  }
  else if (uartHandle->Instance == UART4 || uartHandle->Instance == USART3)
  {
    if (uartHandle->Instance == UART4) __HAL_RCC_UART4_CLK_DISABLE();
    else                               __HAL_RCC_USART3_CLK_DISABLE();
    HAL_GPIO_DeInit(VCP_UART_PORT, VCP_PC10_Pin | VCP_PC11_Pin);
    if (uartHandle->hdmatx) HAL_DMA_DeInit(uartHandle->hdmatx);
    if (uartHandle->hdmarx) HAL_DMA_DeInit(uartHandle->hdmarx);
    HAL_NVIC_DisableIRQ((uartHandle->Instance == UART4) ? UART4_IRQn : USART3_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel3_IRQn);
  }
  else if (uartHandle->Instance == USART2)
  {
    __HAL_RCC_USART2_CLK_DISABLE();
    HAL_GPIO_DeInit(VCP_USART2_PORT, VCP_PD5_Pin | VCP_PD6_Pin);
    if (uartHandle->hdmatx) HAL_DMA_DeInit(uartHandle->hdmatx);
    if (uartHandle->hdmarx) HAL_DMA_DeInit(uartHandle->hdmarx);
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel2_IRQn);
    HAL_NVIC_DisableIRQ(GPDMA1_Channel3_IRQn);
  }
}
