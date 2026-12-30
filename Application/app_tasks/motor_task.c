//
// MotorTask：安全判断和双模式运动示例
//

#include "motor_task.h"
#include "app_tasks.h"
#include "app_cmd.h"
#include "pid.h"
#include "register_gm6020.h"
#include "../../Component/MOTOR/Motor/motor.h"
#include "bsp_time.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"

static app_safety_t g_safety;
static pid_ctrl_t pid_speed;
static pid_ctrl_t pid_position;
static app_mode_t g_mode;
static float g_angle_reference;
static app_motor_status_t g_status;

void MotorTask_GetStatus(app_motor_status_t *out) {
    if (out==NULL) return;
    taskENTER_CRITICAL();
    *out=g_status;
    taskEXIT_CRITICAL();
}

void StartMotorTask(void *argument)
{
    APP_Safety_Init(&g_safety);
    pid_init(&pid_position,3.0f,0.0f,0.0f,-100.0f,100.0f,-20.0f,20.0f);
    pid_init(&pid_speed,6.0f,0.1f,0.1f,-2000.0f,2000.0f,-2000.0f,2000.0f);
    g_mode=APP_MODE_SPEED;
    g_angle_reference=0.0f;

    uint32_t tick=osKernelGetTickCount();
    uint32_t last_tick=0;
    tick=(tick/10U+1U)*10U;

    for (;;) {
        uint32_t now=osKernelGetTickCount();
        float dt=(last_tick==0)?0.01f:(now-last_tick)/1000.0f;
        last_tick=now;
        if (dt<PID_DT_MIN_S) dt=PID_DT_MIN_S;
        if (dt>PID_DT_MAX_S) dt=PID_DT_MAX_S;

        Remote_t rc;
        bool rc_ok=Remote_GetData(&rc);
        app_cmd_t cmd;
        App_CmdFromRemote(rc_ok?&rc:NULL,&cmd);

        motor_t *motor=App_GetMotor(0);
        app_fb_t fb;
        fb.rpm=motor->feedback.speed_rpm;
        fb.angle_deg=motor->feedback.angle_deg;
        fb.motor_online=motor->online && ((bsp_time_ms()-motor->last_rx_tick)<100U);
        fb.over_temp=motor->feedback.temperature>60.0f;

        app_safety_in_t in={
            .enable_req=cmd.enable,
            .estop=(cmd.mode==APP_MODE_ESTOP),
            .cmd_online=cmd.alive,
            .motor_online=fb.motor_online,
            .over_temp=fb.over_temp,
        };
        app_safety_out_t so;
        app_state_t prev_state=g_safety.state;
        APP_Safety_Step(&g_safety,&in,dt,&so);

        float target_rpm=0.0f;
        float target_angle=fb.angle_deg;
        app_mode_t current_mode=g_mode;
        int16_t target_current=0;

        if (so.output_enable) {
            bool mode_change=(g_mode!=cmd.mode);
            bool entered=(prev_state!=APP_RUN);
            g_mode=cmd.mode;
            current_mode=g_mode;

            if (g_mode==APP_MODE_POSITION) {
                if (mode_change || entered) {
                    g_angle_reference=fb.angle_deg;
                    target_angle=g_angle_reference;
                } else {
                    float off=cmd.target_angle;
                    if (off<-80.0f) off=-80.0f;
                    if (off>80.0f) off=80.0f;
                    target_angle=g_angle_reference+off;
                }
            } else if (g_mode==APP_MODE_SPEED) {
                target_rpm=cmd.target_rpm;
            }

            float target_speed=target_rpm;
            if (g_mode==APP_MODE_POSITION) {
                float err=GM6020_AngleDiffDeg(target_angle,fb.angle_deg);
                target_speed=pid_update(&pid_position,err,0.0f,dt);
            } else {
                pid_reset(&pid_position);
            }
            float u=pid_update(&pid_speed,target_speed,fb.rpm,dt);
            target_current=(int16_t)u;
            (void)motor_set_current(motor,u/16384.0f);
        } else {
            current_mode=g_mode;
            target_current=0;
            (void)motor_set_current(motor,0.0f);
            pid_reset(&pid_position);
            pid_reset(&pid_speed);
        }

        taskENTER_CRITICAL();
        g_status.state=so.state;
        g_status.fault_reason=so.fault_reason;
        g_status.mode=current_mode;
        g_status.target_rpm=target_rpm;
        g_status.target_angle=target_angle;
        g_status.target_current_raw=target_current;
        g_status.pid_enable=so.output_enable;
        taskEXIT_CRITICAL();

        tick+=10U;
        osDelayUntil(tick);
    }
}
