//
// Created by 23146 on 2026/12/28.
//
#include "main.h"
#include "bsp_pwm.h"

extern TIM_HandleTypeDef htim12;

int bsp_pwm_init(void) {
    return (HAL_TIM_PWM_Start(&htim12,TIM_CHANNEL_2)==HAL_OK)?0:-1;
}

int bsp_pwm_set(uint32_t frequency_hz,uint8_t duty_percent) {
    if (frequency_hz==0) return -1;
    uint32_t period=4000000u/frequency_hz;
    if (period<2 || period>65536) return -1;
    if (duty_percent>100)return -1;
    uint32_t arr=period-1;
    uint32_t ccr=duty_percent*period/100;

    __HAL_TIM_SET_AUTORELOAD(&htim12,arr);//频率设置
    __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, ccr);//占空比设置
    return 0;
}


int bsp_pwm_stop(void) {
    __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, 0);
    return 0;
}
