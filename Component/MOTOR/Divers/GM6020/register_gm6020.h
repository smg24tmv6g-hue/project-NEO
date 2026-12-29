//
// Created by 23146 on 2026/12/29.
//

#ifndef PROJECTNEO_REGISTER_GM6020_H
#define PROJECTNEO_REGISTER_GM6020_H

#include <stdint.h>

#define GM6020_MAX_PER_FRAME 4//一帧可以控制4台电机了
typedef struct {
    uint16_t angle;//机械角度0~8191
    int16_t speed;//rpm
    int16_t current;//实际转矩电流
    uint8_t temperature;//温度摄氏度
}GM6020_Feedback_t;

typedef struct {
    uint8_t id;//电机拨码ID(1~7)
    int16_t target_current;//目标电流(码,-16384~16384)
    GM6020_Feedback_t feedback;//最新反馈数据
    uint32_t last_rx_tick;//最后一次收到反馈的时间+
    uint8_t online;//在线标志
}GM6020_t;

void GM6020_Init(GM6020_t *m,uint8_t id);//初始化电机ID
int GM6020_ParseFrame(GM6020_t *m,uint32_t can_id,const uint8_t *data,uint8_t len);//解析帧 成功回1 id不匹配发0
void GM6020_SetCurrent(GM6020_t *m,int16_t cur);//设置驱动电流
int GM6020_PackFrame(const GM6020_t *const motor[],int count,uint8_t group,uint32_t *can_id,uint8_t data[8]);//组帧 塞入帧回1 没有电机回0
float GM6020_AngleToDeg(uint16_t angle);//0~8191换算成0~360
float GM6020_AngleDiffDeg(float target_deg,float actual_deg);//卷绕 防止跳动

#endif //PROJECTNEO_REGISTER_GM6020_H
