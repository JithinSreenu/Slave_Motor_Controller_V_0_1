/******************************************************************************
 * @file    usart.h
 * @author  Jithin Sreenu
 * @brief   EM04 DMC USART/UART Configuration:
 *            - USART1 (PB6/PG10): DMC <-> MCC Master Link
 *            - VCP (switchable UART4/USART3 PC10/PC11 or USART2 PD5/PD6): GUI
 ******************************************************************************/
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart_vcp;

extern DMA_HandleTypeDef  handle_GPDMA1_Channel0;
extern DMA_HandleTypeDef  handle_GPDMA1_Channel1;
extern DMA_HandleTypeDef  handle_GPDMA1_Channel2;
extern DMA_HandleTypeDef  handle_GPDMA1_Channel3;

void MX_USART1_UART_Init(void);
void MX_VCP_UART_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */
