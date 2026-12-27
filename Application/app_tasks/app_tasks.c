#include "app_tasks.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "bsp_led.h"
#include "ws2812_encode.h"
#include "bsp_buzzer.h"
#include "bsp_uart.h"
#include "bsp_imu.h"
#include "bsp_can.h"
#include "pid.h"
#include "gm6020.h"
#include "attitude.h"
#include "remote.h"
#include "app_control.h"
#include "app_cmd.h"
#include <stdio.h>

extern osMessageQueueId_t remote_rxQueueHandle;
extern FDCAN_HandleTypeDef hfdcan1;

static volatile uint32_t flag = 0;
static volatile uint32_t g_last_rx_tick = 0;
static GM6020_t motor1;
static Remote_t g_remote;
static app_out_t g_app_out;

void app_init_hw(void)
{
    bsp_uart_init();
    bsp_buzzer_init();
    bsp_led_boot();
    bsp_led_set(0, 0, 255);

    int imu_ret = bsp_imu_init();
    if (imu_ret == 0) imu_ret = bsp_imu_config();
    printf("imu ret=%d\r\n", imu_ret);
    GM6020_Init(&motor1, 1);
}

void app_init_rtos(void)
{
    bsp_uart_rtos_init();

    can_rxQueueHandle = osMessageQueueNew(16, sizeof(CAN_RX_t), NULL);

    int can_ret = bsp_can_init();
    if (can_ret != 0) {
        bsp_uart_printf("CAN init failed ret=%d err=0x%08lX\r\n",
                        can_ret, (unsigned long)hfdcan1.ErrorCode);
    }

    bsp_uart5_start();
}

bool Remote_GetData(Remote_t *out)
{
    if (out == NULL) return false;
    taskENTER_CRITICAL();
    *out = g_remote;
    taskEXIT_CRITICAL();
    return out->online;
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_15) {
        static uint32_t last_tick = 0;
        uint32_t now = HAL_GetTick();
        if (now - last_tick < 100U) {
            last_tick = now;
            return;
        } else {
            last_tick = now;
            flag = 1;
        }
    }
}

void StartTelemetryTask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    tick = (tick / 200U + 1U) * 200U;
    for (;;) {
        Remote_t rc;
        bool rc_ok = Remote_GetData(&rc);
        app_out_t snap;
        taskENTER_CRITICAL();
        snap = g_app_out;
        taskEXIT_CRITICAL();
        bool motor_online = (HAL_GetTick() - g_last_rx_tick) < 100U;
        bsp_uart_printf("state=%d target_rpm=%.0f target_angle=%.1f actual_angle=%.1f rpm=%d target_current=%d motor_online=%d fault=0x%lX remote_control=%d mode=%d\r\n",
                        (int)snap.state, snap.target_rpm, snap.target_angle, GM6020_AngleToDeg(motor1.feedback.angle),
                        (int)motor1.feedback.speed, (int)motor1.target_current,
                        motor_online ? 1 : 0,
                        (unsigned long)snap.fault_reason, rc_ok ? 1 : 0, (int)snap.mode);
        tick += 200U;
        osDelayUntil(tick);
    }
}

void StartLED_BUZZERTask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    tick = (tick / 10U + 1U) * 10U;
    uint32_t cnt = 0;

    for (;;) {
        bsp_buzzer_tick();

        app_out_t snap;
        taskENTER_CRITICAL();
        snap = g_app_out;
        taskEXIT_CRITICAL();

        bool pressed;
        taskENTER_CRITICAL();
        pressed = (flag != 0);
        flag = 0;
        taskEXIT_CRITICAL();
        if (pressed) {
            bsp_buzzer_beep(2000, 20, 100);
        } else if (snap.state == APP_FAULT && (cnt % 100) == 0) {
            bsp_buzzer_beep(1000, 100, 200);
        }
        switch (snap.state) {
            case APP_INIT:
                if ((cnt % 20U) < 10U) bsp_led_set(255, 255, 0);
                else bsp_led_set(0, 0, 0);
                break;
            case APP_IDLE:
                bsp_led_set(230, 116, 0);
                break;
            case APP_RUN:
                if (snap.mode == APP_MODE_POSITION) bsp_led_set(133, 0, 255);
                else bsp_led_set(0, 160, 255);
                break;
            case APP_FAULT:
                if ((cnt % 10U) < 5U) bsp_led_set(255, 0, 0);
                else bsp_led_set(0, 0, 0);
                break;
            default:
                bsp_led_set(0, 0, 0);
                break;
        }
        cnt++;
        tick += 10U;
        osDelayUntil(tick);
    }
}

void StartPIDTask(void *argument)
{
    static pid_ctrl_t pid_speed;
    static pid_ctrl_t pid_position;
    static app_control_t g_ac;
    APP_Control_Init(&g_ac);
    pid_init(&pid_position, 3.0f, 0.0f, 0.0f, -100.0f, 100.0f, -20.0f, 20.0f);
    pid_init(&pid_speed, 6.0f, 0.1f, 0.1f, -2000.0f, 2000.0f, -2000.0f, 2000.0f);

    uint32_t tick = osKernelGetTickCount();
    uint32_t last_tick = 0;
    tick = (tick / 10U + 1U) * 10U;

    for (;;) {
        uint32_t now = osKernelGetTickCount();
        float dt = (last_tick == 0) ? 0.01f : (now - last_tick) / 1000.0f;
        last_tick = now;
        if (dt < PID_DT_MIN_S) dt = PID_DT_MIN_S;
        if (dt > PID_DT_MAX_S) dt = PID_DT_MAX_S;

        Remote_t rc;
        bool rc_ok = Remote_GetData(&rc);
        app_cmd_t cmd;
        App_CmdFromRemote(rc_ok ? &rc : NULL, &cmd);

        app_fb_t fb;
        fb.rpm = (float)motor1.feedback.speed;
        fb.angle_deg = GM6020_AngleToDeg(motor1.feedback.angle);
        fb.motor_online = (HAL_GetTick() - g_last_rx_tick) < 100U;
        fb.over_temp = motor1.feedback.temperature > 60U;

        app_out_t out;
        APP_Control_Step(&g_ac, &cmd, &fb, dt, &out);
        taskENTER_CRITICAL();
        g_app_out = out;
        taskEXIT_CRITICAL();

        if (out.pid_enable) {
            float target_speed = out.target_rpm;
            if (out.mode == APP_MODE_POSITION) {
                float err = GM6020_AngleDiffDeg(out.target_angle, fb.angle_deg);
                target_speed = pid_update(&pid_position, err, 0.0f, dt);
            } else if (out.mode == APP_MODE_SPEED) {
                target_speed = out.target_rpm;
                pid_reset(&pid_position);
            }
            float u = pid_update(&pid_speed, target_speed, fb.rpm, dt);
            GM6020_SetCurrent(&motor1, (int16_t)u);
        } else {
            GM6020_SetCurrent(&motor1, 0);
            pid_reset(&pid_position);
            pid_reset(&pid_speed);
        }

        tick += 10U;
        osDelayUntil(tick);
    }
}

void CANTxStartTask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    const GM6020_t *motors[] = {&motor1};
    for (;;) {
        uint32_t can_id;
        uint8_t d[8];
        if (GM6020_PackFrame(motors, 1, 0, &can_id, d)) {
            (void)bsp_can_send(can_id, d, 8);
        }
        tick += 1U;
        osDelayUntil(tick);
    }
}

void CANRxStartTask(void *argument)
{
    CAN_RX_t rx_message;
    for (;;) {
        if (osMessageQueueGet(can_rxQueueHandle, &rx_message, NULL, 1000U) == osOK) {
            if (rx_message.id >= 0x204u && rx_message.id <= 0x20Bu && rx_message.data_len == 8) {
                if (GM6020_ParseFrame(&motor1, rx_message.id, rx_message.data, rx_message.data_len)) {
                    motor1.last_rx_tick = HAL_GetTick();
                    motor1.online = 1;
                    g_last_rx_tick = motor1.last_rx_tick;
                }
            }
        }
    }
}

void StartATTITUDETask(void *argument)
{
    static attitude_t attitude;
    attitude_init(&attitude, 2.0f, 0.01f);
    uint32_t tick = osKernelGetTickCount();
    uint32_t last = tick;

    tick = (tick / 5U + 1U) * 5U;
    for (;;) {
        uint32_t now = osKernelGetTickCount();
        float dt = (last == 0) ? 0.005 : (now - last) / 1000.0f;
        last = now;
        if (dt < 0.001f) dt = 0.001f;
        if (dt > 0.05f) dt = 0.05f;
        float amg[3], gdps[3];
        if (bsp_imu_read_scaled(amg, gdps) == 0) {
            float ax = amg[0] * 0.001f;
            float ay = amg[1] * 0.001f;
            float az = amg[2] * 0.001f;
            float gx = gdps[0] * BSP_IMU_DEG_TO_RAD;
            float gy = gdps[1] * BSP_IMU_DEG_TO_RAD;
            float gz = gdps[2] * BSP_IMU_DEG_TO_RAD;
            attitude_update(&attitude, gx, gy, gz, ax, ay, az, dt);
        }
        tick += 5U;
        osDelayUntil(tick);
    }
}

void RemoteStartTask(void *argument)
{
    Remote_Msg_t msg;
    Remote_t temp_remote_t;
    for (;;) {
        uint32_t now = osKernelGetTickCount();
        if (osMessageQueueGet(remote_rxQueueHandle, &msg, NULL, 20U) == osOK) {
            if (Remote_Decode(msg.data, REMOTE_FRAME_LEN, &temp_remote_t)) {
                temp_remote_t.last_update_tick = now;
                temp_remote_t.online = true;
                taskENTER_CRITICAL();
                g_remote = temp_remote_t;
                taskEXIT_CRITICAL();
            }
        }
        taskENTER_CRITICAL();
        if ((now - g_remote.last_update_tick) > REMOTE_TIMEOUT_MS) {
            g_remote.online = false;
        }
        taskEXIT_CRITICAL();
        osDelay(1);
    }
}
