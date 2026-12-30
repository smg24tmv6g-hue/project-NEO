//
// Created by 23146 on 2026/12/27.
//

#ifndef PROJECTNEO_MOTOR_H
#define PROJECTNEO_MOTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MOTOR_MAX_MOTORS 16

typedef struct motor motor_t;

typedef struct {
    float angle_deg;
    float speed_rpm;
    float current_pu;
    float temperature;
} motor_feedback_t;

typedef int (*motor_send_fn)(uint32_t can_id, const uint8_t *data, uint8_t len, void *ctx);

typedef struct {
    int (*set_current)(motor_t *m, float current_pu);
    int (*on_can_rx)(motor_t *m, uint32_t can_id, const uint8_t *data, uint8_t len);
    int (*tx_group)(motor_t *const motors[], uint8_t count, motor_send_fn send, void *ctx);
} motor_operations_t;

struct motor {
    const motor_operations_t *ops;
    uint8_t id;
    motor_feedback_t feedback;
    bool online;
    uint32_t last_rx_tick;
};

int motor_set_current(motor_t *m, float current_pu);
int motor_on_can_rx(motor_t *m, uint32_t can_id, const uint8_t *data, uint8_t len);
int motor_tx_all(motor_t *const motors[], uint8_t count, motor_send_fn send, void *ctx);
int motor_rx_all(motor_t *const motors[], uint8_t count, uint32_t can_id, const uint8_t *data, uint8_t len,uint32_t now_tick);

#endif //PROJECTNEO_MOTOR_H
