//
// Created by 23146 on 2026/11/19.
//
#ifndef BSP_CAN_H
#define BSP_CAN_H
#include <stdint.h>

#include "cmsis_os2.h"

//接收帧队列 ISR塞进去 CANRxTask取出解析
extern osMessageQueueId_t can_rxQueueHandle;

typedef struct {
    uint32_t id;//CAN标识符
    uint8_t  data[8];//原始数据
    uint8_t  data_len;//数据长度(字节)
} CAN_RX_t;

int bsp_can_init(void);
int bsp_can_send(uint32_t id, const uint8_t *data, uint8_t len);
uint32_t bsp_can_get_error(void);

#endif
