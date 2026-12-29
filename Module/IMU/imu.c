//
// IMU姿态接口：传感器读取和姿态解算都放在这里，任务只负责调度。
//

#include "imu.h"
#include "mahony.h"
#include "bmi088.h"
#include "bsp_time.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#define IMU_RAD_TO_DEG 57.2957795f

static mahony_t s_mahony;
static imu_data_t s_data;
static bool s_ready=false;

int IMU_Init(void) {
    memset(&s_data,0,sizeof(s_data));
    mahony_init(&s_mahony,2.0f,0.01f);
    s_ready=false;

    int ret=bmi088_init();
    if (ret==0) ret=bmi088_config();
    if (ret!=0) return ret;

    s_ready=true;
    return 0;
}

int IMU_Update(float dt) {
    if (!s_ready) return -1;

    float acc_mg[3],gyro_dps[3];
    if (bmi088_read_scaled(acc_mg,gyro_dps)!=0) {
        taskENTER_CRITICAL();
        s_data.valid=false;
        taskEXIT_CRITICAL();
        return -2;
    }

    float ax=acc_mg[0]*0.001f;
    float ay=acc_mg[1]*0.001f;
    float az=acc_mg[2]*0.001f;
    float gx=gyro_dps[0]*IMU_DEG_TO_RAD;
    float gy=gyro_dps[1]*IMU_DEG_TO_RAD;
    float gz=gyro_dps[2]*IMU_DEG_TO_RAD;

    mahony_update(&s_mahony,gx,gy,gz,ax,ay,az,dt);

    float roll,pitch,yaw;
    mahony_get_euler(&s_mahony,&roll,&pitch,&yaw);

    taskENTER_CRITICAL();
    s_data.roll_deg=roll*IMU_RAD_TO_DEG;
    s_data.pitch_deg=pitch*IMU_RAD_TO_DEG;
    s_data.yaw_deg=yaw*IMU_RAD_TO_DEG;
    for (int i=0;i<3;i++) {
        s_data.acc_mg[i]=acc_mg[i];
        s_data.gyro_dps[i]=gyro_dps[i];
    }
    s_data.update_ms=bsp_time_ms();
    s_data.valid=true;
    taskEXIT_CRITICAL();
    return 0;
}

bool IMU_GetData(imu_data_t *out) {
    if (out==NULL) return false;
    taskENTER_CRITICAL();
    *out=s_data;
    taskEXIT_CRITICAL();
    return out->valid;
}
