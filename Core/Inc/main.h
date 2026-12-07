/******************************************************************************
 * @file    main.h
 * @brief   Header for main.c — EM04 Damper Motor Card (DMC)
 ******************************************************************************/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32u5xx_hal.h"
#include "board_config.h"

void Error_Handler(void);
void DMC_SetChargePump(uint8_t enable);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
