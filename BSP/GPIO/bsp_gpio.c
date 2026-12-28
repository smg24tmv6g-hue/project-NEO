//
// GPIO
//

#include "bsp_gpio.h"
#include "main.h"

void bsp_gpio_write(bsp_gpio_t pin,bool high) {
    GPIO_PinState level=high?GPIO_PIN_SET:GPIO_PIN_RESET;

    switch (pin) {
        case BSP_GPIO_IMU_ACC_CS:
            HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,level);
            break;
        case BSP_GPIO_IMU_GYRO_CS:
            HAL_GPIO_WritePin(GPIOC,GPIO_PIN_3,level);
            break;
    }
}
