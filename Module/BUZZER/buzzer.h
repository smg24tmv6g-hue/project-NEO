//
// Created by 23146 on 2026/12/28.
//

#ifndef PROJECTNEO_BUZZER_H
#define PROJECTNEO_BUZZER_H

#include <stdint.h>

void buzzer_beep(uint16_t frequency_hz,uint8_t duty_percent,uint16_t duration_ms);//duty_percent取值在0~100 用来调占空比
void buzzer_stop(void);
void buzzer_init(void);
void buzzer_tick(void);


#endif //PROJECTNEO_BUZZER_H
