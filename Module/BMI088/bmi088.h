//
// BMI088
//

#ifndef PROJECTNEO_BMI088_H
#define PROJECTNEO_BMI088_H

#include <stdint.h>

#define BMI088_ACC_LSB_PER_G 5460.0f
#define BMI088_GYRO_LSB_PER_DPS 16.384f
#define IMU_DEG_TO_RAD 0.01745329252f

int bmi088_init(void);
int bmi088_config(void);
int bmi088_read_raw(int16_t acc[3],int16_t gyro[3]);
int bmi088_read_scaled(float acc_mg[3],float gyro_dps[3]);

#endif //PROJECTNEO_BMI088_H
