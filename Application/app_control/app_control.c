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
}

void APP_Control_Step(app_control_t *ac, const app_cmd_t *cmd,
                      const app_fb_t *fb, float dt, app_out_t *out)
{
    if (ac==NULL || cmd==NULL || fb==NULL || out==NULL) return;
    //输出默认值
        out->target_rpm =0.0f;
    out->pid_enable =false;
    out->fault_reason=0;
    //故障检测(叠加状态)
    if (!cmd->alive) out->fault_reason |= APP_FAULT_CMD_LOST;
    if (!fb->motor_online) out->fault_reason |= APP_FAULT_MOTOR_LOST;
    if (fb->over_temp) out->fault_reason |= APP_FAULT_OVER_TEMP;
    bool fault=(out->fault_reason !=0);

    //状态迁移
       switch (ac->state) {
         case APP_INIT:  ac->state = APP_IDLE; break;
         case APP_IDLE:  if (fault) { ac->state = APP_FAULT; }
                         else if (cmd->enable && !ac->enable_prev) {
                             ac->state = APP_RUN;// 上升沿才启动
                         }
                         break;
         case APP_RUN:   if (fault) ac->state = APP_FAULT;
                         else if (!cmd->enable) ac->state = APP_IDLE;
                         break;
         case APP_FAULT: if (cmd->enable && !ac->enable_prev && !fault) {
                             ac->state = APP_RUN;// 必须先松再按
                         }
                         break;
       }
    out->state = ac->state;
    if (ac->state==APP_RUN) {
        out->target_rpm=cmd->target_rpm;
        out->pid_enable=true;
    }
    //更新历史量
    ac->enable_prev = cmd->enable;
    ac->state_time += dt;

}
