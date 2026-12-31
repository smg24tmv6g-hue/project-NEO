//
// 应用层初始化
//

#include "app_init.h"
#include "cmsis_os2.h"
#include "bsp_uart.h"
#include "bsp_can.h"
#include "led.h"
#include "buzzer.h"
#include "imu.h"
#include "remote_uart.h"
#include "app_tasks.h"
#include <stdio.h>

extern osMessageQueueId_t remote_rxQueueHandle;

void app_init_hardware(void)
{
    bsp_uart_init();
    buzzer_init();
    led_boot();
    led_set(0,0,255);

    int imu_ret=IMU_Init();
    printf("imu ret=%d\r\n",imu_ret);
    App_MotorInit();
}

void app_init_rtos(void)
{
    bsp_uart_rtos_init();

    can_rxQueueHandle=osMessageQueueNew(16,sizeof(CAN_RX_t),NULL);

    int can_ret=bsp_can_init();
    if (can_ret!=0) {
        bsp_uart_printf("CAN init failed ret=%d err=0x%08lX\r\n",
                        can_ret,(unsigned long)bsp_can_get_error());
    }

    Remote_UartStart(remote_rxQueueHandle);
}
