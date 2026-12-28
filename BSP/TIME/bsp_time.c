//
// 时间与延时
//

#include "bsp_time.h"
#include "main.h"

uint32_t bsp_time_ms(void) {
    return HAL_GetTick();
}

void bsp_delay_ms(uint32_t ms) {
    HAL_Delay(ms);
}
