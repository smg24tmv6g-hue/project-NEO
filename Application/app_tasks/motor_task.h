//
// MotorTask对外提供的状态快照
//

#ifndef PROJECTNEO_MOTOR_TASK_H
#define PROJECTNEO_MOTOR_TASK_H

#include <stdint.h>
#include "app_safety.h"
#include "../app_types/app_types.h"

typedef struct {
    app_state_t state;
    uint32_t fault_reason;
    app_mode_t mode;
    float target_rpm;
    float target_angle;
    int16_t target_current_raw;
    bool pid_enable;
} app_motor_status_t;

void MotorTask_GetStatus(app_motor_status_t *out);

#endif //PROJECTNEO_MOTOR_TASK_H
