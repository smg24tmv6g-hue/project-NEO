//
// Created by 23146 on 2026/11/19.
//
#ifndef BSP_CAN_H
#define BSP_CAN_H
#define ACC_LSB_PER_G 5460.0f//bmi088datasheet中6g量程的系数
#define GYRO_LSB_PER_DPS 16.384f//2000dps的系数
#define BSP_IMU_DEG_TO_RAD 0.01745329252f

#include <stdint.h>

#include "cmsis_os2.h"

/* RX frame queue: the ISR pushes every received frame here,
 * CANRxTask pops and parses them. */
extern osMessageQueueId_t can_rxQueueHandle;

typedef struct {
    uint32_t id;
    uint8_t  data[8];
    uint8_t  data_len;
} CAN_RX_t;

int bsp_can_init(void);
int bsp_can_send(uint32_t id, const uint8_t *data, uint8_t len);

#endif
