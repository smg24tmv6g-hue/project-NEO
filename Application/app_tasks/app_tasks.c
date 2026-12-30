#include "app_tasks.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "led.h"
#include "buzzer.h"
#include "bsp_uart.h"
#include "bsp_can.h"
#include "../../Component/MOTOR/Motor/motor.h"
#include "../../Component/MOTOR/Divers/GM6020/motor_gm6020.h"
#include "imu.h"
#include "motor_task.h"
#include "../app_types/app_types.h"
#include "remote.h"
#include "bsp_time.h"

extern osMessageQueueId_t remote_rxQueueHandle;

static motor_gm6020_t motor1;
static motor_t *const motor_list[] = {&motor1.base};
static Remote_t g_remote;

uint8_t App_GetMotorCount(void) {
    return (uint8_t)(sizeof(motor_list)/sizeof(motor_list[0]));
}

void App_MotorInit(void)
{
    motor_gm6020_init(&motor1,1);
}

motor_t *App_GetMotor(uint8_t index)
{
    if (index>=App_GetMotorCount()) return NULL;
    return motor_list[index];
}

bool Remote_GetData(Remote_t *out)
{
    if (out == NULL) return false;
    taskENTER_CRITICAL();
    *out = g_remote;
    taskEXIT_CRITICAL();
    return out->online;
}

void StartTelemetryTask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    tick = (tick / 200U + 1U) * 200U;
    for (;;) {
        Remote_t rc;
        bool rc_ok = Remote_GetData(&rc);
        app_motor_status_t snap;
        MotorTask_GetStatus(&snap);
        bool motor_online = motor1.base.online && ((bsp_time_ms() - motor1.base.last_rx_tick) < 100U);
        imu_data_t imu;
        bool imu_ok = IMU_GetData(&imu);
        bsp_uart_printf("state=%d target_rpm=%.0f target_angle=%.1f actual_angle=%.1f rpm=%d target_current=%d motor_online=%d fault=0x%lX remote_control=%d mode=%d imu_ok=%d roll=%.1f pitch=%.1f yaw=%.1f\r\n",
                        (int)snap.state, snap.target_rpm, snap.target_angle, motor1.base.feedback.angle_deg,
                        (int)motor1.base.feedback.speed_rpm, (int)snap.target_current_raw,
                        motor_online ? 1 : 0,
                        (unsigned long)snap.fault_reason, rc_ok ? 1 : 0, (int)snap.mode,
                        imu_ok ? 1 : 0, imu.roll_deg, imu.pitch_deg, imu.yaw_deg);
        bsp_uart_printf("ch1=%d ch2=%d ch3=%d ch4=%d sw1=%d sw2=%d\r\n",rc.ch[0], rc.ch[1], rc.ch[2], rc.ch[3],rc.sw[0], rc.sw[1]);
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

        app_motor_status_t snap;
        MotorTask_GetStatus(&snap);

        if (snap.state == APP_FAULT && (cnt % 100) == 0) {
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
        (void)motor_tx_all(motor_list, App_GetMotorCount(), can_send_adapter, NULL);
        tick += 1U;
        osDelayUntil(tick);
    }
}

void CANRxStartTask(void *argument)
{
    CAN_RX_t rx_message;
    for (;;) {
        if (osMessageQueueGet(can_rxQueueHandle, &rx_message, NULL, 1000U) == osOK) {
            (void)motor_rx_all(motor_list, App_GetMotorCount(), rx_message.id,
                           rx_message.data, rx_message.data_len, bsp_time_ms());
        }
    }
}

void StartATTITUDETask(void *argument)
{
    uint32_t tick = osKernelGetTickCount();
    uint32_t last = tick;

    tick = (tick / 5U + 1U) * 5U;
    for (;;) {
        uint32_t now = osKernelGetTickCount();
        float dt = (last == 0) ? 0.005f : (now - last) / 1000.0f;
        last = now;
        if (dt < 0.001f) dt = 0.001f;
        if (dt > 0.05f) dt = 0.05f;
        (void)IMU_Update(dt);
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
