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
        case APP_INIT:  ac->state = APP_IDLE; break;//初始化完成状态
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
                out->target_angle=fb->angle_deg;//speed进入position使用反馈角度 进行无扰转模式
                if (out->target_angle<-80.0f) out->target_angle=-80.0f;
                if (out->target_angle>80.0f) out->target_angle=80.0f;
            }else {
                out->target_angle=cmd->target_angle;
                if (out->target_angle<-80.0f) out->target_angle=-80.0f;
                if (out->target_angle>80.0f) out->target_angle=80.0f;//没有变化则用控制层 并进行角度限制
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



