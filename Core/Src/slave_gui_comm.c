/******************************************************************************
 * @file    slave_gui_comm.c
 * @brief   EM04 DMC GUI & Telemetry Serial Interface (VCP UART4/USART3/USART2)
 ******************************************************************************/
#include "slave_gui_comm.h"
#include "slave_comm_master.h"
#include "poly_sensor.h"
#include "motor_driver.h"
#include "adc_dual.h"
#include "usart.h"
#include "main.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

extern PID_Controller_t g_pid1;
extern PID_Controller_t g_pid2;

#define GUI_RX_DMA_BUF_SIZE   128
static uint8_t gui_rx_dma_buf[GUI_RX_DMA_BUF_SIZE];
static char    gui_cmd_buf[128];
static uint8_t gui_cmd_idx = 0;
static char    tx_line[340];

static void gui_send_ack(const char *ack)
{
    uint16_t len = (uint16_t)strlen(ack);
    HAL_UART_Transmit(&huart_vcp, (uint8_t *)ack, len, 50);
    MASTER_COMM_SendTunnelText(ack, len);
}

void GUI_COMM_Init(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&huart_vcp, gui_rx_dma_buf, GUI_RX_DMA_BUF_SIZE);
}

void GUI_COMM_SendTelemetry(float cmd1, float cmd2,
                            float spool1, float spool2,
                            uint16_t adc1, uint16_t adc2,
                            const PID_Controller_t *pid1,
                            const PID_Controller_t *pid2)
{
    int len = snprintf(tx_line, sizeof(tx_line),
        "{\"c1\":%.2f,\"c2\":%.2f,\"f1\":%.2f,\"f2\":%.2f,"
        "\"a1\":%u,\"a2\":%u,\"e1\":%.2f,\"e2\":%.2f,"
        "\"kp1\":%.2f,\"ki1\":%.2f,\"kd1\":%.2f,"
        "\"kp2\":%.2f,\"ki2\":%.2f,\"kd2\":%.2f,"
        "\"o1\":%.1f,\"o2\":%.1f,"
        "\"i1\":%.1f,\"i2\":%.1f,\"nfault\":%u}\r\n",
        (double)cmd1, (double)cmd2, (double)spool1, (double)spool2,
        (unsigned)adc1, (unsigned)adc2, (double)pid1->error, (double)pid2->error,
        (double)pid1->Kp, (double)pid1->Ki, (double)pid1->Kd,
        (double)pid2->Kp, (double)pid2->Ki, (double)pid2->Kd,
        (double)pid1->output, (double)pid2->output,
        (double)g_sensors.m1_current_mA, (double)g_sensors.m2_current_mA,
        (unsigned)MOTOR_GetFaultReason());

    if (len > 0 && (huart_vcp.gState == HAL_UART_STATE_READY)) {
        HAL_UART_Transmit_DMA(&huart_vcp, (uint8_t *)tx_line, (uint16_t)len);
    }
}

void GUI_COMM_SendConfig(void)
{
    float c1[POLY_COEFF_COUNT], c2[POLY_COEFF_COUNT];
    POLY_GetCoeffs(0, c1);
    POLY_GetCoeffs(1, c2);

    char cfg_msg[420];
    int len = snprintf(cfg_msg, sizeof(cfg_msg),
        "{\"type\":\"CONFIG\","
        "\"pid1\":{\"kp\":%.3f,\"ki\":%.3f,\"kd\":%.3f,\"kp_lim\":%.1f,\"ki_lim\":%.1f,\"kd_lim\":%.1f},"
        "\"pid2\":{\"kp\":%.3f,\"ki\":%.3f,\"kd\":%.3f,\"kp_lim\":%.1f,\"ki_lim\":%.1f,\"kd_lim\":%.1f},"
        "\"poly1\":[%.6f,%.6f,%.6e,%.6e,%.6e,%.6e],"
        "\"poly2\":[%.6f,%.6f,%.6e,%.6e,%.6e,%.6e]}\r\n",
        (double)g_pid1.Kp, (double)g_pid1.Ki, (double)g_pid1.Kd, (double)g_pid1.Kp_limit, (double)g_pid1.Ki_limit, (double)g_pid1.Kd_limit,
        (double)g_pid2.Kp, (double)g_pid2.Ki, (double)g_pid2.Kd, (double)g_pid2.Kp_limit, (double)g_pid2.Ki_limit, (double)g_pid2.Kd_limit,
        (double)c1[0], (double)c1[1], (double)c1[2], (double)c1[3], (double)c1[4], (double)c1[5],
        (double)c2[0], (double)c2[1], (double)c2[2], (double)c2[3], (double)c2[4], (double)c2[5]);

    if (len > 0) {
        HAL_UART_Transmit(&huart_vcp, (uint8_t *)cfg_msg, (uint16_t)len, 100);
        MASTER_COMM_SendTunnelText(cfg_msg, (uint16_t)len);
    }
}

void GUI_COMM_ExecuteCommand(char *cmd)
{
    char *p = cmd;
    while (*p) {
        if (*p == '\r' || *p == '\n') *p = '\0';
        p++;
    }
    if (strlen(cmd) == 0) return;

    if (strncasecmp(cmd, "SET_CMD", 7) == 0) {
        int m = 0; float ang = 0.0f;
        if (sscanf(cmd + 7, "%d %f", &m, &ang) >= 2) {
            if (m == 1) g_master_comm.target_angle1 = ang;
            else if (m == 2) g_master_comm.target_angle2 = ang;
            g_master_comm.last_rx_tick = HAL_GetTick();
            g_master_comm.link_alive = 1;
        }
    }
    else if (strncasecmp(cmd, "SET_DUAL", 8) == 0) {
        float c1 = 0.0f, c2 = 0.0f;
        if (sscanf(cmd + 8, "%f %f", &c1, &c2) >= 2) {
            g_master_comm.target_angle1 = c1;
            g_master_comm.target_angle2 = c2;
            g_master_comm.last_rx_tick = HAL_GetTick();
            g_master_comm.link_alive = 1;
            gui_send_ack("{\"status\":\"OK\",\"cmd\":\"SET_DUAL\"}\r\n");
        }
    }
    else if (strncasecmp(cmd, "STANCE", 6) == 0) {
        g_master_comm.last_gait_state = 1;
        g_master_comm.target_angle1 = 35.0f;
        g_master_comm.target_angle2 = 10.0f;
        g_master_comm.last_rx_tick = HAL_GetTick();
        g_master_comm.link_alive = 1;
        gui_send_ack("{\"status\":\"OK\",\"mode\":\"STANCE\",\"c1\":35.0,\"c2\":10.0}\r\n");
    }
    else if (strncasecmp(cmd, "SWING", 5) == 0) {
        g_master_comm.last_gait_state = 0;
        g_master_comm.target_angle1 = 0.0f;
        g_master_comm.target_angle2 = 0.0f;
        g_master_comm.last_rx_tick = HAL_GetTick();
        g_master_comm.link_alive = 1;
        gui_send_ack("{\"status\":\"OK\",\"mode\":\"SWING\",\"c1\":0.0,\"c2\":0.0}\r\n");
    }
    else if (strncasecmp(cmd, "SET_STATE", 9) == 0) {
        int st = 0;
        if (sscanf(cmd + 9, "%d", &st) == 1) {
            g_master_comm.last_gait_state = (st == 1) ? 1 : 0;
            g_master_comm.target_angle1 = (st == 1) ? 35.0f : 0.0f;
            g_master_comm.target_angle2 = (st == 1) ? 10.0f : 0.0f;
            g_master_comm.last_rx_tick = HAL_GetTick();
            g_master_comm.link_alive = 1;
            gui_send_ack((st == 1)
                ? "{\"status\":\"OK\",\"state\":\"STANCE\",\"c1\":35.0,\"c2\":10.0}\r\n"
                : "{\"status\":\"OK\",\"state\":\"SWING\",\"c1\":0.0,\"c2\":0.0}\r\n");
        }
    }
    else if (strncasecmp(cmd, "SET_PID", 7) == 0) {
        int m = 0; float kp = 0, ki = 0, kd = 0;
        if (sscanf(cmd + 7, "%d %f %f %f", &m, &kp, &ki, &kd) >= 4) {
            if (m == 1) PID_SetTunings(&g_pid1, kp, ki, kd);
            else if (m == 2) PID_SetTunings(&g_pid2, kp, ki, kd);
            gui_send_ack("{\"status\":\"OK\",\"msg\":\"PID_UPDATED\"}\r\n");
        }
    }
    else if (strncasecmp(cmd, "SET_LIMITS", 10) == 0) {
        int m = 0; float kpl = 0, kil = 0, kdl = 0;
        if (sscanf(cmd + 10, "%d %f %f %f", &m, &kpl, &kil, &kdl) >= 4) {
            if (m == 1) PID_SetLimits(&g_pid1, kpl, kil, kdl, g_pid1.out_min, g_pid1.out_max);
            else if (m == 2) PID_SetLimits(&g_pid2, kpl, kil, kdl, g_pid2.out_min, g_pid2.out_max);
            gui_send_ack("{\"status\":\"OK\",\"msg\":\"LIMITS_UPDATED\"}\r\n");
        }
    }
    else if (strncasecmp(cmd, "SET_POLY", 8) == 0) {
        int m = 0; float a[6] = {0};
        if (sscanf(cmd + 8, "%d %f %f %f %f %f %f", &m, &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) >= 7) {
            if (m == 1) POLY_SetCoeffs(0, a);
            else if (m == 2) POLY_SetCoeffs(1, a);
            gui_send_ack("{\"status\":\"OK\",\"msg\":\"POLY_UPDATED\"}\r\n");
        }
    }
    else if (strncasecmp(cmd, "SAVE_FLASH", 10) == 0) {
        POLY_SaveToFlash();
        gui_send_ack("{\"status\":\"OK\",\"msg\":\"FLASH_SAVED\"}\r\n");
    }
    else if (strncasecmp(cmd, "GET_CONFIG", 10) == 0) {
        GUI_COMM_SendConfig();
    }
    else if (strncasecmp(cmd, "CLEAR_FAULT", 11) == 0) {
        MOTOR_ClearFault();
        gui_send_ack("{\"status\":\"OK\",\"msg\":\"FAULT_CLEARED\"}\r\n");
    }
    else if (strncasecmp(cmd, "LINK_CAN", 8) == 0) {
        gui_send_ack("{\"status\":\"OK\",\"master\":\"FDCAN1(PB8/PB9)\"}\r\n");
        HAL_Delay(5);
        MASTER_COMM_SetLinkMode(1U);
    }
    else if (strncasecmp(cmd, "LINK_UART", 9) == 0) {
        gui_send_ack("{\"status\":\"OK\",\"master\":\"USART1(PB6/PG10)\"}\r\n");
        HAL_Delay(5);
        MASTER_COMM_SetLinkMode(0U);
    }
    else if (strncasecmp(cmd, "GET_BOARD", 9) == 0) {
        char info[192];
        snprintf(info, sizeof(info),
            "{\"type\":\"BOARD\",\"card\":\"DMC_EM04\",\"supply\":\"%s\",\"vref\":\"%s\","
            "\"vcp\":\"%s\",\"swap\":%u,\"sensor\":\"%s\",\"master\":\"%s\"}\r\n",
            DMC_USE_SMPS_SUPPLY ? "SMPS" : "LDO",
            DMC_USE_INTERNAL_VREFBUF ? "2.5V_INT" : "3.3V_EXT",
            (DMC_VCP_PORT == DMC_VCP_PORT_UART4) ? "UART4(PC10/11)" :
            ((DMC_VCP_PORT == DMC_VCP_PORT_USART3) ? "USART3(PC10/11)" : "USART2(PD5/6)"),
            (unsigned)DMC_VCP_SWAP_TXRX,
            DMC_SENSOR_MODE_SINCOS ? "SINCOS(PB1/PC0)" : "ANALOG(PA5/PA6)",
            MASTER_COMM_GetLinkMode() ? "FDCAN1(PB8/PB9)" : "USART1(PB6/PG10)");
        gui_send_ack(info);
    }
    else if (strncasecmp(cmd, "STOP", 4) == 0) {
        MOTOR_SetEnable(0);
        gui_send_ack("{\"status\":\"OK\",\"msg\":\"MOTORS_STOPPED\"}\r\n");
    }
    else if (strncasecmp(cmd, "RUN", 3) == 0) {
        MOTOR_SetEnable(1);
        gui_send_ack("{\"status\":\"OK\",\"msg\":\"MOTORS_RUNNING\"}\r\n");
    }
}

void GUI_COMM_ProcessByte(uint8_t ch)
{
    if (ch == '\n' || ch == '\r') {
        if (gui_cmd_idx > 0) {
            gui_cmd_buf[gui_cmd_idx] = '\0';
            GUI_COMM_ExecuteCommand(gui_cmd_buf);
            gui_cmd_idx = 0;
        }
    } else {
        if (gui_cmd_idx < sizeof(gui_cmd_buf) - 1) {
            gui_cmd_buf[gui_cmd_idx++] = (char)ch;
        } else {
            gui_cmd_idx = 0;
        }
    }
}

void GUI_COMM_RxEvent(uint16_t size)
{
    for (uint16_t i = 0; i < size; i++) {
        GUI_COMM_ProcessByte(gui_rx_dma_buf[i]);
    }
    HAL_UARTEx_ReceiveToIdle_DMA(&huart_vcp, gui_rx_dma_buf, GUI_RX_DMA_BUF_SIZE);
}
