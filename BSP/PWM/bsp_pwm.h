//
// Created by 23146 on 2026/12/28.
//

#ifndef PROJECTNEO_BSP_PWM_H
#define PROJECTNEO_BSP_PWM_H
#include <stdint.h>

int bsp_pwm_init(void);
int bsp_pwm_set(uint32_t frequency_hz,uint8_t duty_percent);
int bsp_pwm_stop(void);



#endif //PROJECTNEO_BSP_PWM_H
