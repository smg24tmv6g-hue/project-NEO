//
// Created by 23146 on 2026/11/14.
//
#include "bsp_buzzer.h"
#include "../../Application/main/main.h"
extern TIM_HandleTypeDef htim12;
static uint32_t beep_until=0;
void bsp_buzzer_init(void) {
    HAL_TIM_PWM_Start(&htim12, TIM_CHANNEL_2);//开通道
}
void bsp_buzzer_beep(uint16_t frequency_hz,uint8_t duty_percent,uint16_t duration_ms) {
    if (frequency_hz<100u || frequency_hz>2000u) return;
    if (duration_ms==0) return;
    if (duty_percent>100) duty_percent = 100;
    bsp_buzzer_tick();
    uint32_t period = 4000000u/frequency_hz;
    if (period<2u) period=2u;
    uint16_t arr=(uint16_t)(period-1u);
    uint16_t ccr=(uint16_t)(duty_percent *period/100u);
    __HAL_TIM_SET_AUTORELOAD(&htim12,arr);//2kHz=4MHz/2000
    __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, ccr);//占空比50%
    beep_until = HAL_GetTick()+duration_ms;
}//调音调大小和持续时间
void bsp_buzzer_stop(void) {
    __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, 0);
    beep_until = 0;
}//清空CRR
void bsp_buzzer_tick(void) {
    if (beep_until!=0&&HAL_GetTick()>=beep_until)
        bsp_buzzer_stop();
}//调完静音