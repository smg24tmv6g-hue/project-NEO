//
// IMU姿态接口：传感器读取和姿态解算都放在这里，任务只负责调度。
//

#ifndef PROJECTNEO_IMU_H
#define PROJECTNEO_IMU_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float roll_deg;
    float pitch_deg;
    float yaw_deg;
    float acc_mg[3];
    float gyro_dps[3];
    uint32_t update_ms;
    bool valid;
} imu_data_t;

int IMU_Init(void);
int IMU_Update(float dt);
bool IMU_GetData(imu_data_t *out);

#endif //PROJECTNEO_IMU_H
