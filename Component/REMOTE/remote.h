//
// Created by 23146 on 2026/12/1.
#ifndef REMOTE_H
#define REMOTE_H

#include <stdint.h>
#include <stdbool.h>
#include "stddef.h"
#define REMOTE_FRAME_LEN 18
#define REMOTE_CH_CENTER 1024
#define REMOTE_CH_MIN 364
#define REMOTE_CH_MAX 1684
#define REMOTE_TIMEOUT_MS 200U

typedef struct {
    uint8_t data[REMOTE_FRAME_LEN];//原始18字节DBUS帧
} Remote_Msg_t;

typedef struct {
    uint16_t ch[4];//四个通道
    uint8_t sw;//S1 右拨杆
    bool online;//在线状态
    uint32_t last_update_tick;//最后一次有效帧的系统tick
} Remote_t;

bool Remote_Decode(const uint8_t *buf, uint16_t len, Remote_t *out);//数据解析

float Remote_Normalize(uint16_t ch);//通道换算成一般值

#endif
