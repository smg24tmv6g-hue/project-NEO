#include "app_tasks.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "led.h"
#include "buzzer.h"
#include "bsp_uart.h"
#include "bmi088.h"
#include "bsp_can.h"
#include "pid.h"
#include "gm6020.h"
#include "motor.h"
#include "motor_gm6020.h"
#include "attitude.h"
#include "remote.h"
#include "remote_uart.h"
#include "app_control.h"
#include "app_cmd.h"
#include <stdio.h>

extern osMessageQueueId_t remote_rxQueueHandle;
extern FDCAN_HandleTypeDef hfdcan1;

static volatile uint32_t flag = 0;
static volatile uint32_t g_last_rx_tick = 0;
static motor_gm6020_t motor1;
static motor_t *const motor_list[] = {&motor1.base};
static volatile int16_t g_target_current_raw = 0;
static Remote_t g_remote;
static app_out_t g_app_out;

void app_init_hw(void)
{
    bsp_uart_init();
    buzzer_init();
    led_boot();
    led_set(0, 0, 255);

    int imu_ret = bmi088_init();
    if (imu_ret == 0) imu_ret = bmi088_config();
    printf("imu ret=%d\r\n", imu_ret);
    motor_gm6020_init(&motor1, 1);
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

    Remote_UartStart(remote_rxQueueHandle);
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
                        (int)snap.state, snap.target_rpm, snap.target_angle, motor1.base.feedback.angle_deg,
                        (int)motor1.base.feedback.speed_rpm, (int)g_target_current_raw,
                        motor_online ? 1 : 0,
                        (unsigned long)snap.fault_reason, rc_ok ? 1 : 0, (int)snap.mode);
        tick += 200U;
        osDelayUntil(tick);
    }
}

void StartLED_BUZZERTask(void *argument)
{
    uint32_t tick =osKernelGetTickCount();
    tick = (tick /10U+1U) *10U;
    uint32_t cnt =0;

    for (;;) {
        buzzer_tick();

        app_out_t snap;
        taskENTER_CRITICAL();
        snap= g_app_out;
        taskEXIT_CRITICAL();

        bool pressed;
        taskENTER_CRITICAL();
        pressed =(flag != 0);
        flag = 0;
        taskEXIT_CRITICAL();
        if (pressed) {
            buzzer_beep(2000,20,100);
        } else if (snap.state == APP_FAULT && (cnt % 100) == 0) {
            buzzer_beep(1000,100,200);
        }
        switch (snap.state) {
            case APP_INIT:
                if ((cnt % 20U) < 10U) led_set(255,255,0);
                else led_set(0,0,0);
                break;
            case APP_IDLE:
                led_set(230,116,0);
                break;
            case APP_RUN:
                if (snap.mode == APP_MODE_POSITION) led_set(133,0,255);
                else led_set(0,160,255);
                break;
            case APP_FAULT:
                if (cnt % 20U<10U) led_set(255,0,0);
                else led_set(0,233,145);
                break;
            default:
                led_set(0,0,0);
                break;
        }
        cnt++;
        tick += 10U;
        osDelayUntil(tick);
    }
}

void StartMotorTask(void *argument)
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
        fb.rpm = motor1.base.feedback.speed_rpm;
        fb.angle_deg = motor1.base.feedback.angle_deg;
        fb.motor_online = (HAL_GetTick() - g_last_rx_tick) < 100U;
        fb.over_temp = motor1.base.feedback.temperature > 60.0f;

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
            g_target_current_raw = (int16_t)u;
            motor_set_current(&motor1.base, u / 16384.0f);
        } else {
            g_target_current_raw = 0;
            motor_set_current(&motor1.base, 0.0f);
            pid_reset(&pid_position);
            pid_reset(&pid_speed);
        }

        tick += 10U;
        osDelayUntil(tick);
    }
}

static int can_send_adapter(uint32_t id, const uint8_t *data,
                            uint8_t len, void *ctx)
{
    (void)ctx;
    return bsp_can_send(id, data, len);
}

void CANTxStartTask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    for (;;) {
        (void)motor_tx_all(motor_list, 1, can_send_adapter, NULL);
        tick += 1U;
        osDelayUntil(tick);
    }
}

void CANRxStartTask(void *argument)
{
    CAN_RX_t rx_message;
    for (;;) {
        if (osMessageQueueGet(can_rxQueueHandle, &rx_message, NULL, 1000U) == osOK) {
            if (motor_rx_all(motor_list, 1, rx_message.id,
                             rx_message.data, rx_message.data_len) > 0) {
                motor1.base.last_rx_tick = HAL_GetTick();
                motor1.base.online = true;
                g_last_rx_tick = motor1.base.last_rx_tick;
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

    tick =(tick/5U+1U) *5U;
    for (;;) {
        uint32_t now = osKernelGetTickCount();
        float dt =(last==0) ? 0.005 : (now - last) / 1000.0f;
        last = now;
        if (dt < 0.001f) dt = 0.001f;
        if (dt > 0.05f) dt = 0.05f;
        float amg[3], gdps[3];
         static uint32_t dbg=0;
        if (bmi088_read_scaled(amg, gdps) == 0) {
            if ((++dbg%100U)==0) {
                bsp_uart_printf("acc=%.0f %.0f %.0f gyro=%.1f %.1f %.1f\r\n",
                                amg[0],amg[1],amg[2],gdps[0],gdps[1],gdps[2]);
            }
            float ax = amg[0] *0.001f;
            float ay = amg[1] *0.001f;
            float az = amg[2] *0.001f;
            float gx = gdps[0] *IMU_DEG_TO_RAD;
            float gy = gdps[1] *IMU_DEG_TO_RAD;
            float gz = gdps[2] *IMU_DEG_TO_RAD;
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
