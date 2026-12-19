//
// Created by 23146 on 2026/12/4.
//
#include "app_control.h"

void APP_Control_Init(app_control_t *ac)
{
    if (ac==NULL) return;
    ac->state=APP_INIT;
    ac->enable_prev=false;
    ac->state_time=0;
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
    out->mode=ac->mode;//默认模式为上一次保存的
    //故障检测(叠加状态)
    if (!cmd->alive) out->fault_reason |= APP_FAULT_CMD_LOST;
    if (!fb->motor_online) out->fault_reason |= APP_FAULT_MOTOR_LOST;
    if (fb->over_temp) out->fault_reason |= APP_FAULT_OVER_TEMP;
    if (cmd->mode==APP_MODE_ESTOP) out->fault_reason |= APP_FAULT_ESTOP;
    bool fault=(out->fault_reason !=0);
    app_state_t prev_state=ac->state;
    //状态迁移
    switch (ac->state) {
        case APP_INIT:  ac->state = fault ?APP_FAULT:APP_IDLE; break;//初始化完成状态 有fault_reason直接进入FAULT状态
        case APP_IDLE:  if (fault) { ac->state = APP_FAULT; }
        else if (cmd->enable && !ac->enable_prev) {
            ac->state = APP_RUN;// 上升沿才启动
        }
            break;
        case APP_RUN:   if (fault) ac->state = APP_FAULT;
        else if (!cmd->enable) ac->state = APP_IDLE;
            break;
        case APP_FAULT: if (cmd->enable && !ac->enable_prev && !fault) {
            ac->state = APP_RUN;// 必须先松再按 创造一个上升沿
        }
            break;
    }
    //进入RUN状态时的模式选择
    if (ac->state==APP_RUN) {
        bool mode_change=(ac->mode!=cmd->mode);//判断模式是否变化
        bool entered=(prev_state!=APP_RUN);//从其他状态进入到RUN状态
        ac->mode=cmd->mode;
        out->mode=ac->mode;
        out->pid_enable=true;
        if (ac->mode==APP_MODE_POSITION) {
            if (mode_change || entered) {
                ac->angle_reference=fb->angle_deg;//将反馈角度设置为当前的参考角度作为相对0°
                out->target_angle=ac->angle_reference;//目标偏移为0° 无扰进入position
            }else {
                float off=cmd->target_angle;//控制摇杆给予偏移角度
                if (off<-80.0f) off=-80.0f;
                if (off>80.0f) off=80.0f;//没有变化则用控制层 软限位进行角度限制
                out->target_angle=off+ac->angle_reference;
            }
        }else if (ac->mode==APP_MODE_SPEED) {
            out->target_rpm=cmd->target_rpm;
        }
    }

    out->state = ac->state;
    //更新历史量
    ac->enable_prev = cmd->enable;
    if (prev_state!=ac->state) {
        ac->state_time=0;//没有状态变化时清零
    }else {
        ac->state_time += dt;//状态改变就统计新状态持续时间
    }
 }



