//
// Created by 23146 on 2026/11/20.
//
#ifndef BSP_IMU_H
#define BSP_IMU_H
#include "stdint.h"

#define ACC_LSB_PER_G 5460.0f//bmi088数据手册中6g量程的系数
#define GYRO_LSB_PER_DPS 16.384f//2000dps的系数
#define BSP_IMU_DEG_TO_RAD 0.01745329252f

int bsp_imu_init(void);//总线和从机id通过
int bsp_imu_config(void);//复位/使能/量程/ODR
int bsp_imu_read_raw(int16_t acc[3], int16_t gyro[3]);//初始最低有效位计数
int bsp_imu_read_scaled(float acc_mg[3], float gyro_dps[3]);//带单位的换算值

#endif //BSP_IMU_H
