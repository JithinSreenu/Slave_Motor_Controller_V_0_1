/******************************************************************************
 * @file    slave_gui_comm.h
 * @brief   USART1 GUI and Telemetry Serial Interface
 ******************************************************************************/

#ifndef SLAVE_GUI_COMM_H
#define SLAVE_GUI_COMM_H

#include <stdint.h>
#include "motor_pid.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Initialize USART1 GUI communication
 */
void GUI_COMM_Init(void);

/**
 * @brief  Process incoming bytes from GUI / Console
 */
void GUI_COMM_ProcessByte(uint8_t ch);

/**
 * @brief  Idle-line RX callback for GUI USART1
 */
void GUI_COMM_RxEvent(uint16_t size);

/**
 * @brief  Send high-rate JSON telemetry line to GUI
 */
void GUI_COMM_SendTelemetry(float cmd1, float cmd2,
                            float spool1, float spool2,
                            uint16_t adc1, uint16_t adc2,
                            const PID_Controller_t *pid1,
                            const PID_Controller_t *pid2);

/**
 * @brief  Print configuration response to GUI
 */
void GUI_COMM_SendConfig(void);
void GUI_COMM_ExecuteCommand(char *cmd);

#ifdef __cplusplus
}
#endif

#endif /* SLAVE_GUI_COMM_H */
