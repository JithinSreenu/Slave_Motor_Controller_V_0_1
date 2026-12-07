/******************************************************************************
 * @file    slave_comm_master.h
 * @brief   EM04 DMC <-> MCC Communication Handler:
 *            - DMC_MASTER_LINK_CAN == 0 (default): USART1 (PB6 TX / PG10 RX)
 *            - DMC_MASTER_LINK_CAN == 1          : FDCAN1 (PB8 RX / PB9 TX)
 ******************************************************************************/
#ifndef SLAVE_COMM_MASTER_H
#define SLAVE_COMM_MASTER_H

#include <stdint.h>
#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MASTER_SYNC_BYTE            0xA5
#define MASTER_TYPE_SPOOL_FEEDBACK  0x01
#define MASTER_TYPE_STATE_CMD       0x02
#define MASTER_TYPE_DUAL_CMD        0x03
#define MASTER_TYPE_DUAL_FEEDBACK   0x05
#define MASTER_TYPE_CLI_TUNNEL      0x10U

#define MASTER_CAN_ID_STATUS        0x101U  /* DMC -> MCC */
#define MASTER_CAN_ID_CMD           0x102U  /* MCC -> DMC */

typedef struct {
    uint8_t  last_gait_state;
    float    target_angle1;
    float    target_angle2;
    uint32_t last_rx_tick;
    uint32_t rx_frame_count;
    uint32_t crc_error_count;
    uint8_t  link_alive;
} MasterComm_State_t;

extern MasterComm_State_t g_master_comm;
extern FDCAN_HandleTypeDef hfdcan1;

void     MASTER_COMM_Init(void);
uint8_t  MASTER_COMM_SetLinkMode(uint8_t use_can);
uint8_t  MASTER_COMM_GetLinkMode(void);
void     MASTER_COMM_Service(void);
void     MASTER_COMM_RxEvent(uint16_t size);
void     MASTER_COMM_RxError(void);
void     MASTER_COMM_SendFeedback(uint16_t spool1_x100, uint16_t spool2_x100,
                                  uint16_t adc1_raw, uint16_t adc2_raw);
void     MASTER_COMM_SendExtStatus(float cmd1, float cmd2,
                                   float spool1, float spool2,
                                   float i1_mA, float i2_mA,
                                   uint8_t nfault, uint8_t enabled);
void     MASTER_COMM_SendTunnelText(const char *txt, uint16_t len);
uint16_t MASTER_COMM_Crc16(const uint8_t *data, uint16_t len);
void     MASTER_COMM_CheckFreshness(void);

#ifdef __cplusplus
}
#endif

#endif /* SLAVE_COMM_MASTER_H */
