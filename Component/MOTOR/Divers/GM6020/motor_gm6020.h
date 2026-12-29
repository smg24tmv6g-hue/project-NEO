//
// Created by 23146 on 2026/12/27.
//

#ifndef PROJECTNEO_MOTOR_GM6020_H
#define PROJECTNEO_MOTOR_GM6020_H

#include "../../Motor/motor.h"
#include "register_gm6020.h"

typedef struct {
    motor_t base;
    GM6020_t gm6020;
}motor_gm6020_t;

void motor_gm6020_init(motor_gm6020_t *m,uint8_t id);







#endif //PROJECTNEO_MOTOR_GM6020_H
