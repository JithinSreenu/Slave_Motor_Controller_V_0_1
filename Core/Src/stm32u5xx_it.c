/******************************************************************************
 * @file    stm32u5xx_it.c
 * @brief   Interrupt Service Routines for EM04 DMC Slave Controller
 ******************************************************************************/
#include "main.h"
#include "stm32u5xx_it.h"
#include "usart.h"
#include "slave_gui_comm.h"
#include "slave_comm_master.h"

void NMI_Handler(void)         { while (1) {} }
void HardFault_Handler(void)   { while (1) {} }
void MemManage_Handler(void)   { while (1) {} }
void BusFault_Handler(void)    { while (1) {} }
void UsageFault_Handler(void)  { while (1) {} }
__attribute__((weak)) void SVC_Handler(void)    {}
void DebugMon_Handler(void)    {}
__attribute__((weak)) void PendSV_Handler(void) {}

__attribute__((weak)) void vApplicationTickHook(void)
{
    HAL_IncTick();
}

void GPDMA1_Channel0_IRQHandler(void)
{
    if (handle_GPDMA1_Channel0.Instance != NULL) HAL_DMA_IRQHandler(&handle_GPDMA1_Channel0);
}

void GPDMA1_Channel1_IRQHandler(void)
{
    if (handle_GPDMA1_Channel1.Instance != NULL) HAL_DMA_IRQHandler(&handle_GPDMA1_Channel1);
}

void GPDMA1_Channel2_IRQHandler(void)
{
    if (handle_GPDMA1_Channel2.Instance != NULL) HAL_DMA_IRQHandler(&handle_GPDMA1_Channel2);
}

void GPDMA1_Channel3_IRQHandler(void)
{
    if (handle_GPDMA1_Channel3.Instance != NULL) HAL_DMA_IRQHandler(&handle_GPDMA1_Channel3);
}

void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

void UART4_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart_vcp);
}

void USART3_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart_vcp);
}

void USART2_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart_vcp);
}

void FDCAN1_IT0_IRQHandler(void)
{
    HAL_FDCAN_IRQHandler(&hfdcan1);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart == &huart_vcp) {
        GUI_COMM_RxEvent(Size);
    } else if (huart->Instance == USART1) {
        MASTER_COMM_RxEvent(Size);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    __HAL_UART_CLEAR_OREFLAG(huart);
    __HAL_UART_CLEAR_FEFLAG(huart);
    __HAL_UART_CLEAR_NEFLAG(huart);

    if (huart == &huart_vcp) {
        GUI_COMM_Init();
    } else if (huart->Instance == USART1) {
        MASTER_COMM_RxError();
    }
}
