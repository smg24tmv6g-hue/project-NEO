//
// Created by 23146 on 2026/11/14.
//

#ifndef PROJECTNEO_BSP_BUZZER_H
#define PROJECTNEO_BSP_BUZZER_H
#include <stdint.h>

void bsp_buzzer_beep(uint16_t frequency_hz,uint8_t duty_percent,uint16_t duration_ms);//duty_percent取值在0~100 用来调占空比
void bsp_buzzer_stop(void);
void bsp_buzzer_init(void);
void bsp_buzzer_tick(void);
#endif //PROJECTNEO_BSP_BUZZER_H
