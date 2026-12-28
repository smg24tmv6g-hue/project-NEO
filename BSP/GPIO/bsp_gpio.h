//
// GPIO
//

#ifndef PROJECTNEO_BSP_GPIO_H
#define PROJECTNEO_BSP_GPIO_H

#include <stdbool.h>

typedef enum {
    BSP_GPIO_IMU_ACC_CS=0,
    BSP_GPIO_IMU_GYRO_CS,
}bsp_gpio_t;

void bsp_gpio_write(bsp_gpio_t pin,bool high);

#endif //PROJECTNEO_BSP_GPIO_H
