//
// Created by 23146 on 2026/11/29.
//
#ifndef MAHONY_H
#define MAHONY_H
#include <stdint.h>

#define MAHONY_DT_MIN_S 0.0005f
#define MAHONY_DT_MAX_S 0.050f

typedef struct {
    float kp;//姿态误差比例
    float ki;//零偏积分增益
    float q[4];//四元数 w,x,y,z
    float integral[3];//误差积分
    float roll, pitch, yaw;//单位rad
    int inited;//是否已初始化
} mahony_t;

void mahony_init(mahony_t *a, float kp, float ki);//初始化系数

void mahony_update(mahony_t *a,
      float gx, float gy, float gz,
      float ax, float ay, float az,
      float dt);//更新六轴值

void mahony_get_euler(const mahony_t *a, float *roll, float *pitch, float *yaw);//把三轴角度取出来

void mahony_reset(mahony_t *a);//保留参数
#endif