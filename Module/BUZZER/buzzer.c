//
// Created by 23146 on 2026/12/28.
//

#include "buzzer.h"

#include "bsp_time.h"
#include "bsp_pwm.h"


static uint32_t beep_until=0;
void buzzer_init(void) {
    bsp_pwm_init();
}

void buzzer_beep(uint16_t frequency_hz,uint8_t duty_percent,uint16_t duration_ms) {
    if (frequency_hz<100u || frequency_hz>2000u) return;
    if (duration_ms==0) return;
    if (duty_percent>100) duty_percent =100;
    buzzer_tick();
    bsp_pwm_set(frequency_hz,duty_percent);
    beep_until = bsp_time_ms()+duration_ms;
    return;
}//调音调大小和持续时间

void buzzer_tick(void) {
    if (beep_until!=0&&bsp_time_ms()>=beep_until)
        buzzer_stop();
}//调完静音

void buzzer_stop(void) {
    bsp_pwm_stop();
    beep_until = 0;
}//清空CRR

