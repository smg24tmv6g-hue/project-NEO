//
// Created by 23146 on 2026/12/27.
//

#include "motor.h"



int motor_set_current(motor_t *m,float current_pu) {
    if (m==NULL || m->ops==NULL || m->ops->set_current==NULL) {
        return -1;
    }
    if (current_pu>1.0f) current_pu=1.0f;
    if (current_pu<-1.0f) current_pu=-1.0f;
    return m->ops->set_current(m,current_pu);
}

int motor_on_can_rx(motor_t *m,uint32_t can_id,const uint8_t *data,uint8_t len) {
    if (m==NULL || m->ops==NULL || m->ops->on_can_rx==NULL) {
        return -1;
    }
    return m->ops->on_can_rx(m,can_id,data,len);
}

int motor_tx_all(motor_t *const motors[], uint8_t count, motor_send_fn send, void *ctx) {
    if (motors==NULL || send==NULL || count==0 || count>MOTOR_MAX_MOTORS) return -1;
    bool handled[MOTOR_MAX_MOTORS]={false};

    for (uint8_t i=0;i<count;i++) {
        if (handled[i]==true)continue;
        if (motors[i]==NULL || motors[i]->ops==NULL) continue;
        const motor_operations_t *ops=motors[i]->ops;
        motor_t *motor_group[MOTOR_MAX_MOTORS]={NULL};
        uint8_t motor_group_count=0;

        for (uint8_t j=0;j<count;j++) {
            if (handled[j]==false && motors[j]!=NULL && motors[j]->ops==ops) {
                motor_group[motor_group_count++]=motors[j];
                handled[j]=true;
            }
        }
        if (ops->tx_group!=NULL) {
            int ret=ops->tx_group(motor_group,motor_group_count,send,ctx);
            if (ret<0) return ret;
        }
    }
    return 0;
}

int motor_rx_all(motor_t *const motors[], uint8_t count, uint32_t can_id, const uint8_t *data, uint8_t len,uint32_t now_tick) {
    if (motors==NULL || data==NULL) return -1;
    if (count==0 || count>MOTOR_MAX_MOTORS) return -1;
    int hits=0;
    for (int i=0;i<count;i++) {
        if (motors[i]!=NULL) {
            uint8_t n=motor_on_can_rx(motors[i],can_id,data,len);
            if (n==1) {
                motors[i]->online=true;
                motors[i]->last_rx_tick=now_tick;
                hits++;
            }
        }
    }
    return hits;
}