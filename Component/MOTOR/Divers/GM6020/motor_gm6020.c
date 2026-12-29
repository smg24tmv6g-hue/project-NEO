//
// Created by 23146 on 2026/12/27.
//

#include "motor_gm6020.h"

#include "stdint.h"



static int gm6020_set_current(motor_t *base,float current_pu) {
    motor_gm6020_t *m = (motor_gm6020_t *)base;
    int32_t raw=(int32_t)(current_pu*16384.0f);
    GM6020_SetCurrent(&m->gm6020,(int16_t) raw);
    return 0;
}

static int gm6020_on_can_rx(motor_t *base, uint32_t can_id, const uint8_t *data, uint8_t len) {
    motor_gm6020_t *m = (motor_gm6020_t *)base;
    if (GM6020_ParseFrame(&m->gm6020,can_id,data,len)) {
        base->feedback.angle_deg=GM6020_AngleToDeg(m->gm6020.feedback.angle);
        base->feedback.current_pu=(float)m->gm6020.feedback.current/16384.0f;
        base->feedback.speed_rpm=(float)m->gm6020.feedback.speed;
        base->feedback.temperature=(float)m->gm6020.feedback.temperature;
    } else return 0;
    return 1;
}

static int gm6020_tx_group(motor_t  *const motors[],uint8_t count,motor_send_fn send,void *ctx) {
    if (motors==NULL || send==NULL) return -1;
    if (count==0 || count>MOTOR_MAX_MOTORS) return -1;

    const GM6020_t *gm6020s[MOTOR_MAX_MOTORS];
    uint8_t n=0;
    for (uint8_t i=0;i<count;i++) {
        if (motors[i]==NULL) continue;
        motor_gm6020_t *m=(motor_gm6020_t *)motors[i];
        gm6020s[n++]=&m->gm6020;
    }
    for (uint8_t group=0;group<2;group++) {
        uint32_t can_id;
        uint8_t data[8];
        if (!GM6020_PackFrame(gm6020s,(int)n,group,&can_id,data)) {
            continue;
        }
        int ret=send(can_id,data,8,ctx);
        if (ret<0) return ret;
    }
    return 0;
}

static const motor_operations_t gm6020_ops = {
    .set_current=gm6020_set_current,
    .on_can_rx=gm6020_on_can_rx,
    .tx_group=gm6020_tx_group,
};

void motor_gm6020_init(motor_gm6020_t *m,uint8_t id) {
    if (m==NULL) return;
    GM6020_Init(&m->gm6020,id);

    m->base.ops=&gm6020_ops;
    m->base.id=m->gm6020.id;

    m->base.feedback.current_pu=0.0f;
    m->base.feedback.speed_rpm=0.0f;
    m->base.feedback.temperature=0.0f;
    m->base.feedback.angle_deg=0.0f;

    m->base.online=false;
    m->base.last_rx_tick=0;
}