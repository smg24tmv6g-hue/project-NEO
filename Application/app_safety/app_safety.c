//
// 安全状态机：只判断现在是否允许输出。
//

#include "app_safety.h"

void APP_Safety_Init(app_safety_t *s)
{
    if (s == NULL) return;
    s->state = APP_INIT;
    s->enable_prev = false;
    s->state_time = 0.0f;
}

void APP_Safety_Step(app_safety_t *s,
                     const app_safety_in_t *in,
                     float dt,
                     app_safety_out_t *out)
{
    if (s==NULL || in==NULL || out==NULL) return;

    out->fault_reason =0;
    out->output_enable =false;

    // 故障检测，多个故障可以叠加。
    if (!in->cmd_online) out->fault_reason |= APP_FAULT_CMD_LOST;
    if (!in->motor_online) out->fault_reason |= APP_FAULT_MOTOR_LOST;
    if (in->over_temp) out->fault_reason |= APP_FAULT_OVER_TEMP;
    if (in->estop) out->fault_reason |= APP_FAULT_ESTOP;

    bool fault = (out->fault_reason != 0);
    app_state_t prev_state = s->state;

    switch (s->state) {
        case APP_INIT:
            s->state = fault ? APP_FAULT : APP_IDLE;
            break;
        case APP_IDLE:
            if (fault) {
                s->state = APP_FAULT;
            } else if (in->enable_req && !s->enable_prev) {
                s->state = APP_RUN;
            }
            break;
        case APP_RUN:
            if (fault) {
                s->state = APP_FAULT;
            } else if (!in->enable_req) {
                s->state = APP_IDLE;
            }
            break;
        case APP_FAULT:
            if (in->enable_req && !s->enable_prev && !fault) {
                s->state =APP_RUN;
            }
            break;
    }

    out->state =s->state;
    out->output_enable =(s->state ==APP_RUN);

    // 更新历史量。
    s->enable_prev =in->enable_req;
    if (prev_state !=s->state) {
        s->state_time =0.0f;
    } else {
        s->state_time +=dt;
    }
}
