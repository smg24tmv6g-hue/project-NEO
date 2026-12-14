//
// Created by 23146 on 2026/11/29.
//
#ifndef ATTITUDE_H
#define ATTITUDE_H
#include <stdint.h>

#define ATT_DT_MIN_S 0.0005f
#define ATT_DT_MAX_S 0.050f

typedef struct {
    float kp;//姿态误差比例
    float ki;//零偏积分增益
    float q[4];//四元数 w,x,y,z
    float integral[3];//误差积分
    float roll, pitch, yaw;//单位rad
    int inited;//是否已初始化
} attitude_t;

void attitude_init(attitude_t *a, float kp, float ki);//初始化系数

void attitude_update(attitude_t *a,
      float gx, float gy, float gz,
      float ax, float ay, float az,
      float dt);//更新六轴值

void attitude_get_euler(const attitude_t *a, float *roll, float *pitch, float *yaw);//把三轴角度取出来

void attitude_reset(attitude_t *a);//保留参数
#endif