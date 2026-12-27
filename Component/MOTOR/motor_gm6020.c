//
// Created by 23146 on 2026/12/27.
//

#include "motor_gm6020.h"
#include "motor.h"
#include "stdio.h"
#include "stdint.h"


typedef struct {
    motor_t base;
    GM6020 gm;

}motor_gm6020_t;

static int gm6020_set_current(motor_t *base,float current) {
    int32_t raw=(int32_t)(current_pu*16384.0f);
    
}