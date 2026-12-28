//
// Created by 23146 on 2026/12/4.
//
#include "app_control.h"

void APP_Control_Init(app_control_t *ac)
{
    if (ac==NULL) return;
    APP_Safety_Init(&ac->safety);
    ac->mode=APP_MODE_SPEED;
    ac->angle_reference=0.0f;
}

void APP_Control_Step(app_control_t *ac, const app_cmd_t *cmd,
                      const app_fb_t *fb, float dt, app_out_t *out)
{
    if (ac==NULL || cmd==NULL || fb==NULL || out==NULL) return;
    //输出默认值
    out->target_rpm=0.0f;
    out->target_angle=fb->angle_deg;
    out->pid_enable=false;
    out->fault_reason=0;
    out->mode=ac->mode;//模式沿用上次

    //安全状态机只决定能否输出
    app_safety_in_t in = {
        .enable_req=cmd->enable,
        .estop=(cmd->mode==APP_MODE_ESTOP),
        .cmd_online=cmd->alive,
        .motor_online=fb->motor_online,
        .over_temp=fb->over_temp,
    };
    app_safety_out_t so;
    app_state_t prev_state=ac->safety.state;
    APP_Safety_Step(&ac->safety,&in,dt,&so);

    out->state=so.state;
    out->fault_reason=so.fault_reason;
    out->pid_enable=so.output_enable;

    //只有安全状态允许输出时，才计算运动目标
    if (so.output_enable) {
        bool mode_change=(ac->mode!=cmd->mode);//判断模式是否变化
        bool entered=(prev_state!=APP_RUN);//从其他状态进入到RUN状态
        ac->mode=cmd->mode;
        out->mode=ac->mode;
        if (ac->mode==APP_MODE_POSITION) {
            if (mode_change || entered) {
                ac->angle_reference=fb->angle_deg;//进位置模式时 用当前角度当0°
                out->target_angle=ac->angle_reference;//先给0偏移 无扰
            }else {
                float off=cmd->target_angle;//摇杆给的偏移
                if (off<-80.0f) off=-80.0f;
                if (off>80.0f) off=80.0f;//限制±80°
                out->target_angle=off+ac->angle_reference;
            }
        }else if (ac->mode==APP_MODE_SPEED) {
            out->target_rpm=cmd->target_rpm;
        }
    }
}
