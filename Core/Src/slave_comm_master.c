/******************************************************************************
 * @file    slave_comm_master.c
 * @brief   EM04 DMC <-> MCC Communication Implementation (Runtime USART1 / FDCAN1)
 ******************************************************************************/
#include "slave_comm_master.h"
#include "slave_gui_comm.h"
#include "usart.h"
#include <string.h>

#define MASTER_RX_DMA_BUF_SIZE   128
#define MASTER_CARRY_MAX         128
#define MASTER_TUNNEL_MAX_CHUNK  108

static uint8_t master_rx_buf[MASTER_RX_DMA_BUF_SIZE];
static uint8_t master_carry[MASTER_CARRY_MAX];
static uint16_t master_carry_len = 0;

static volatile uint8_t s_link_can = (DMC_MASTER_LINK_CAN ? 1U : 0U);
static uint8_t s_uart_inited = 0;
static uint8_t s_can_inited  = 0;

static char s_tunnel_cmd_buf[128];
static volatile uint8_t s_tunnel_cmd_pending = 0;

FDCAN_HandleTypeDef hfdcan1;

MasterComm_State_t g_master_comm = {
    .last_gait_state = 0,
    .target_angle1   = 0.0f,
    .target_angle2   = 0.0f,
    .last_rx_tick    = 0,
    .rx_frame_count  = 0,
    .crc_error_count = 0,
    .link_alive      = 0
};

uint16_t MASTER_COMM_Crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1U) crc = (crc >> 1) ^ 0xA001U;
            else crc >>= 1;
        }
    }
    return crc;
}

static void put_i16_le(uint8_t *p, int16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
}

static void MASTER_COMM_ProcessFrame(const uint8_t *frame, uint16_t len)
{
    if (len < 6U || frame[0] != MASTER_SYNC_BYTE) return;

    uint8_t type = frame[1];
    uint8_t payload_len = frame[2];
    if ((uint16_t)(3U + payload_len + 2U) > len) return;

    uint16_t rx_crc   = (uint16_t)frame[3U + payload_len] | ((uint16_t)frame[4U + payload_len] << 8);
    uint16_t calc_crc = MASTER_COMM_Crc16(frame, (uint16_t)(3U + payload_len));
    if (rx_crc != calc_crc) {
        g_master_comm.crc_error_count++;
        return;
    }

    if (type == MASTER_TYPE_STATE_CMD && payload_len == 1U) {
        uint8_t state = frame[3];
        g_master_comm.last_gait_state = state;
        if (state == 0U) {
            g_master_comm.target_angle1 = 0.0f;
            g_master_comm.target_angle2 = 0.0f;
        } else {
            g_master_comm.target_angle1 = 35.0f;
            g_master_comm.target_angle2 = 10.0f;
        }
        g_master_comm.last_rx_tick = HAL_GetTick();
        g_master_comm.rx_frame_count++;
        g_master_comm.link_alive = 1U;
    }
    else if (type == MASTER_TYPE_DUAL_CMD && payload_len == 4U) {
        int16_t cmd1 = (int16_t)((uint16_t)frame[3] | ((uint16_t)frame[4] << 8));
        int16_t cmd2 = (int16_t)((uint16_t)frame[5] | ((uint16_t)frame[6] << 8));
        g_master_comm.target_angle1 = (float)cmd1 / 100.0f;
        g_master_comm.target_angle2 = (float)cmd2 / 100.0f;
        g_master_comm.last_rx_tick = HAL_GetTick();
        g_master_comm.rx_frame_count++;
        g_master_comm.link_alive = 1U;
    }
    else if (type == MASTER_TYPE_CLI_TUNNEL && payload_len > 0U && payload_len < sizeof(s_tunnel_cmd_buf)) {
        if (!s_tunnel_cmd_pending) {
            memcpy(s_tunnel_cmd_buf, &frame[3], payload_len);
            s_tunnel_cmd_buf[payload_len] = '\0';
            s_tunnel_cmd_pending = 1U;
        }
        g_master_comm.last_rx_tick = HAL_GetTick();
        g_master_comm.rx_frame_count++;
        g_master_comm.link_alive = 1U;
    }
}

static void feed_bytes(const uint8_t *buf, uint16_t size)
{
    for (uint16_t i = 0; i < size; i++) {
        uint8_t b = buf[i];

        if (master_carry_len == 0U) {
            if (b == MASTER_SYNC_BYTE) {
                master_carry[master_carry_len++] = b;
            }
        } else if (master_carry_len <= 2U) {
            master_carry[master_carry_len++] = b;
            if (master_carry_len == 3U && master_carry[2] > (MASTER_CARRY_MAX - 6U)) {
                master_carry_len = 0U;
            }
        } else {
            uint16_t expected_total = (uint16_t)(3U + master_carry[2] + 2U);
            master_carry[master_carry_len++] = b;

            if (master_carry_len >= expected_total) {
                MASTER_COMM_ProcessFrame(master_carry, master_carry_len);
                master_carry_len = 0U;
            } else if (master_carry_len >= sizeof(master_carry)) {
                master_carry_len = 0U;
            }
        }
    }
}

static void MX_FDCAN1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_FDCAN1;
    PeriphClkInit.Fdcan1ClockSelection = RCC_FDCAN1CLKSOURCE_PLL1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) Error_Handler();

    __HAL_RCC_FDCAN1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin       = DMC_CAN_RX_Pin | DMC_CAN_TX_Pin;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF9_FDCAN1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(FDCAN1_IT0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(FDCAN1_IT0_IRQn);

    hfdcan1.Instance                  = FDCAN1;
    hfdcan1.Init.ClockDivider         = FDCAN_CLOCK_DIV1;
    hfdcan1.Init.FrameFormat          = FDCAN_FRAME_CLASSIC;
    hfdcan1.Init.Mode                 = FDCAN_MODE_NORMAL;
    hfdcan1.Init.AutoRetransmission   = ENABLE;
    hfdcan1.Init.TransmitPause        = DISABLE;
    hfdcan1.Init.ProtocolException    = DISABLE;
    hfdcan1.Init.NominalPrescaler     = 20;
    hfdcan1.Init.NominalSyncJumpWidth = 1;
    hfdcan1.Init.NominalTimeSeg1      = 13;
    hfdcan1.Init.NominalTimeSeg2      = 2;
    hfdcan1.Init.DataPrescaler        = 1;
    hfdcan1.Init.DataSyncJumpWidth    = 1;
    hfdcan1.Init.DataTimeSeg1         = 1;
    hfdcan1.Init.DataTimeSeg2         = 1;
    hfdcan1.Init.StdFiltersNbr        = 1;
    hfdcan1.Init.ExtFiltersNbr        = 0;
    hfdcan1.Init.TxFifoQueueMode      = FDCAN_TX_FIFO_OPERATION;
    if (HAL_FDCAN_Init(&hfdcan1) != HAL_OK) Error_Handler();

    FDCAN_FilterTypeDef filt = {0};
    filt.IdType       = FDCAN_STANDARD_ID;
    filt.FilterIndex  = 0;
    filt.FilterType   = FDCAN_FILTER_MASK;
    filt.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filt.FilterID1    = MASTER_CAN_ID_CMD;
    filt.FilterID2    = 0x7FFU;
    HAL_FDCAN_ConfigFilter(&hfdcan1, &filt);
    HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT, FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
    HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0);
    HAL_FDCAN_Start(&hfdcan1);
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if (hfdcan->Instance == FDCAN1 && (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)) {
        FDCAN_RxHeaderTypeDef hdr;
        uint8_t data[8];
        while (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &hdr, data) == HAL_OK) {
            if (hdr.Identifier == MASTER_CAN_ID_CMD) {
                uint8_t n = (uint8_t)(hdr.DataLength & 0x0FU);
                if (n > 8U) n = 8U;
                if (n > 0U) feed_bytes(data, n);
            }
        }
    }
}

static void master_comm_deinit_current(void)
{
    master_carry_len = 0U;
    if (s_uart_inited) {
        HAL_UART_Abort(&huart1);
        HAL_UART_DeInit(&huart1);
        s_uart_inited = 0U;
    }
    if (s_can_inited) {
        HAL_NVIC_DisableIRQ(FDCAN1_IT0_IRQn);
        HAL_FDCAN_Stop(&hfdcan1);
        HAL_FDCAN_DeInit(&hfdcan1);
        s_can_inited = 0U;
    }
}

uint8_t MASTER_COMM_SetLinkMode(uint8_t use_can)
{
    uint8_t target = use_can ? 1U : 0U;
    master_comm_deinit_current();
    s_link_can = target;

    if (s_link_can) {
        HAL_GPIO_WritePin(CAN_STB_GPIO_Port,  CAN_STB_Pin,  GPIO_PIN_RESET);
        HAL_GPIO_WritePin(CAN_SHDN_GPIO_Port, CAN_SHDN_Pin, GPIO_PIN_RESET);
        MX_FDCAN1_Init();
        s_can_inited = 1U;
    } else {
        HAL_GPIO_WritePin(CAN_STB_GPIO_Port,  CAN_STB_Pin,  GPIO_PIN_SET);
        HAL_GPIO_WritePin(CAN_SHDN_GPIO_Port, CAN_SHDN_Pin, GPIO_PIN_SET);
        MX_USART1_UART_Init();
        s_uart_inited = 1U;
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, master_rx_buf, MASTER_RX_DMA_BUF_SIZE);
    }
    return 1U;
}

uint8_t MASTER_COMM_GetLinkMode(void)
{
    return s_link_can;
}

void MASTER_COMM_Init(void)
{
    MASTER_COMM_SetLinkMode(DMC_MASTER_LINK_CAN ? 1U : 0U);
}

void MASTER_COMM_RxEvent(uint16_t size)
{
    if (!s_link_can && s_uart_inited) {
        feed_bytes(master_rx_buf, size);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, master_rx_buf, MASTER_RX_DMA_BUF_SIZE);
    }
}

void MASTER_COMM_RxError(void)
{
    if (!s_link_can && s_uart_inited) {
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, master_rx_buf, MASTER_RX_DMA_BUF_SIZE);
    }
}

static void master_comm_send_bytes(const uint8_t *data, uint16_t len, uint8_t wait_if_busy)
{
    static const uint32_t dlc_tbl[9] = {
        FDCAN_DLC_BYTES_0, FDCAN_DLC_BYTES_1, FDCAN_DLC_BYTES_2,
        FDCAN_DLC_BYTES_3, FDCAN_DLC_BYTES_4, FDCAN_DLC_BYTES_5,
        FDCAN_DLC_BYTES_6, FDCAN_DLC_BYTES_7, FDCAN_DLC_BYTES_8
    };
    if (data == NULL || len == 0U) return;

    if (s_link_can) {
        if (!s_can_inited) return;
        for (uint16_t off = 0; off < len; off += 8U) {
            uint8_t chunk[8] = {0};
            uint16_t rem = (uint16_t)(len - off);
            uint8_t n = (rem > 8U) ? 8U : (uint8_t)rem;
            memcpy(chunk, &data[off], n);

            FDCAN_TxHeaderTypeDef hdr = {0};
            hdr.Identifier          = MASTER_CAN_ID_STATUS;
            hdr.IdType              = FDCAN_STANDARD_ID;
            hdr.TxFrameType         = FDCAN_DATA_FRAME;
            hdr.DataLength          = dlc_tbl[n];
            hdr.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
            hdr.BitRateSwitch       = FDCAN_BRS_OFF;
            hdr.FDFormat            = FDCAN_CLASSIC_CAN;
            hdr.TxEventFifoControl  = FDCAN_NO_TX_EVENTS;

            uint32_t t0 = HAL_GetTick();
            while (HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1) == 0U) {
                if (!wait_if_busy || (HAL_GetTick() - t0) > 5U) return;
            }
            (void)HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &hdr, chunk);
        }
    } else {
        if (!s_uart_inited) return;
        static uint8_t s_uart_tx_buf[128];
        if (len > sizeof(s_uart_tx_buf)) len = sizeof(s_uart_tx_buf);
        uint32_t t0 = HAL_GetTick();
        while (HAL_UART_GetState(&huart1) & HAL_UART_STATE_BUSY_TX) {
            if (!wait_if_busy || (HAL_GetTick() - t0) > 10U) return;
        }
        memcpy(s_uart_tx_buf, data, len);
        HAL_UART_Transmit_DMA(&huart1, s_uart_tx_buf, len);
    }
}

void MASTER_COMM_SendFeedback(uint16_t spool1_x100, uint16_t spool2_x100,
                              uint16_t adc1_raw, uint16_t adc2_raw)
{
    (void)spool2_x100; (void)adc1_raw; (void)adc2_raw;
    uint8_t frame[7];
    frame[0] = MASTER_SYNC_BYTE;
    frame[1] = MASTER_TYPE_SPOOL_FEEDBACK;
    frame[2] = 2U;
    frame[3] = (uint8_t)(spool1_x100 & 0xFFU);
    frame[4] = (uint8_t)(spool1_x100 >> 8);
    uint16_t crc = MASTER_COMM_Crc16(frame, 5U);
    frame[5] = (uint8_t)(crc & 0xFFU);
    frame[6] = (uint8_t)(crc >> 8);

    master_comm_send_bytes(frame, sizeof(frame), 0U);
}

void MASTER_COMM_SendExtStatus(float cmd1, float cmd2,
                               float spool1, float spool2,
                               float i1_mA, float i2_mA,
                               uint8_t nfault, uint8_t enabled)
{
    uint8_t frame[19];
    frame[0] = MASTER_SYNC_BYTE;
    frame[1] = MASTER_TYPE_DUAL_FEEDBACK;
    frame[2] = 14U;
    put_i16_le(&frame[3],  (int16_t)(spool1 * 100.0f));
    put_i16_le(&frame[5],  (int16_t)(spool2 * 100.0f));
    put_i16_le(&frame[7],  (int16_t)(cmd1 * 100.0f));
    put_i16_le(&frame[9],  (int16_t)(cmd2 * 100.0f));
    put_i16_le(&frame[11], (int16_t)(i1_mA * 10.0f));
    put_i16_le(&frame[13], (int16_t)(i2_mA * 10.0f));
    frame[15] = nfault;
    frame[16] = (uint8_t)((enabled ? 0x01U : 0x00U)
                        | (s_link_can ? 0x04U : 0x00U)
                        | (g_master_comm.link_alive ? 0x08U : 0x00U));
    uint16_t crc = MASTER_COMM_Crc16(frame, 17U);
    frame[17] = (uint8_t)(crc & 0xFFU);
    frame[18] = (uint8_t)(crc >> 8);

    master_comm_send_bytes(frame, sizeof(frame), 0U);
}

void MASTER_COMM_SendTunnelText(const char *txt, uint16_t len)
{
    if (txt == NULL || len == 0U) return;
    uint8_t frame[5U + MASTER_TUNNEL_MAX_CHUNK];
    for (uint16_t off = 0; off < len; off += MASTER_TUNNEL_MAX_CHUNK) {
        uint16_t rem = (uint16_t)(len - off);
        uint8_t n = (rem > MASTER_TUNNEL_MAX_CHUNK) ? MASTER_TUNNEL_MAX_CHUNK : (uint8_t)rem;
        frame[0] = MASTER_SYNC_BYTE;
        frame[1] = MASTER_TYPE_CLI_TUNNEL;
        frame[2] = n;
        memcpy(&frame[3], &txt[off], n);
        uint16_t crc = MASTER_COMM_Crc16(frame, (uint16_t)(3U + n));
        frame[3U + n] = (uint8_t)(crc & 0xFFU);
        frame[4U + n] = (uint8_t)(crc >> 8);
        master_comm_send_bytes(frame, (uint16_t)(5U + n), 1U);
    }
}

void MASTER_COMM_Service(void)
{
    if (s_tunnel_cmd_pending) {
        char local_cmd[128];
        __disable_irq();
        memcpy(local_cmd, s_tunnel_cmd_buf, sizeof(local_cmd));
        s_tunnel_cmd_pending = 0U;
        __enable_irq();
        GUI_COMM_ExecuteCommand(local_cmd);
    }
}

void MASTER_COMM_CheckFreshness(void)
{
    if (HAL_GetTick() - g_master_comm.last_rx_tick > 200U) {
        g_master_comm.link_alive = 0U;
    }
}
