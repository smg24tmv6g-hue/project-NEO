//
// Created by 23146 on 2026/12/4.
//

#ifndef APP_CONTROL_H
#define APP_CONTROL_H
#include <stdint.h>
#include <stdbool.h>
#include "stddef.h"
#include "app_safety.h"

typedef enum {
    APP_MODE_SPEED=0,//速度模式
    APP_MODE_POSITION=1,//位置模式
    APP_MODE_ESTOP=2,//停止
}app_mode_t;

typedef struct {
    float target_rpm;//目标转速rpm
    bool enable;//使能请求
    bool alive;//指令源在线
    float target_angle;//位置模式下的目标偏移 摇杆只给+-90°
    app_mode_t mode;
}app_cmd_t;//指令层

typedef struct {
    float rpm;//实际转速rpm
    bool motor_online;//电机反馈是否新鲜
    bool over_temp;//是否过温
    float angle_deg;//实际角度 勿扰切换的时候使用
}app_fb_t;//反馈数据

typedef struct {
    app_state_t state;//当前状态
    float target_rpm;//速度模式pid的目标
    float target_angle;//位置模式下的绝对目标角度(参考角度+偏移角度)
    bool pid_enable;//pid使能 false使能失败
    uint32_t fault_reason;//故障原因位标志
    app_mode_t mode;//当前生效模式
}app_out_t;

typedef struct {
    app_safety_t safety;//安全状态机
    app_mode_t mode;//上一拍的模式
    float angle_reference;//位置模式下的参考角度
}app_control_t;
void APP_Control_Init(app_control_t *ac);

void APP_Control_Step(app_control_t *ac,const app_cmd_t *cmd,const app_fb_t *fd,float dt,app_out_t *out);

#endif //APP_CONTROL_H
