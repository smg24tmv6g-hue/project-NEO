#include "app_control.h"
//
// Created by 23146 on 2026/12/14.
//
void App_Control_step(app_control_t *ac,const app_cmd_t *cmd,const app_fb_t *fb,float dt,app_out_t *out) {
    if (ac==NULl || fb==NUll || cmd==NULL || out==NUll) return;
    out->target_rpm=0.0f;
    out->pid_enable=false;
    out->fault_reason=0;
    if (!cmd->alive) out->fault_reason |= APP_FAULT_CMD_LOST;
    if (!fb->motor_online) out->fault_reason |= APP_FAULT_MOTOR_LOST;
    if (fb->over_temp) out->fault_reason |= APP_FAULT_OVER_TEMP;
    bool fault=(out->fault_reason!=0);
    switch (ac->state) {
        case APP_INIT:ac->state=APP_IDLE;break;
        case APP_IDLE:if (fault) {
            ac->state=APP_FAULT;
        }else if (cmd->enable&&ac->enable_prev){
            ac->state=APP_RUN;
        }break;
        case APP_RUN:if (fault) {
            ac->state=APP_FAULT;
        }else if (!cmd->enable) {
            ac->state=APP_IDLE;
        }break;
        case APP_FAULT:if (cmd->enable && !ac->enable_prev && !fault) {
            ac->state=APP_RUN;
        }break;
    }
    out->state=ac->state;
    if (ac->state==APP_RUN) {
        out->state=ac->state;
        out->pid_enable=true;
    }
    ac->enable_prev=cmd->enable;
    ac->state_time+=dt;
}