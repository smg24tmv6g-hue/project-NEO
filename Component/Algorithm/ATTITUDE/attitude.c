//
// Created by 23146 on 2026/11/29.
// Mahony AHRS: gyro integration + accelerometer gravity correction.
// Pure math, no hardware dependency (host-testable).
//
#include "attitude.h"
#include <math.h>

/* clamp for the gyro-bias estimator (rad/s) */
#define ATT_INTEGRAL_MAX 0.5f

static void attitude_update_euler(attitude_t *a)
{
    float q0 = a->q[0], q1 = a->q[1], q2 = a->q[2], q3 = a->q[3];
    a->roll = atan2f(2.0f * (q0 * q1 + q2 * q3),
                     1.0f - 2.0f * (q1 * q1 + q2 * q2));
    float sp = 2.0f * (q0 * q2 - q3 * q1);
    if (sp >  1.0f) sp =  1.0f;
    if (sp < -1.0f) sp = -1.0f;
    a->pitch = asinf(sp);
    a->yaw = atan2f(2.0f * (q0 * q3 + q1 * q2),
                    1.0f - 2.0f * (q2 * q2 + q3 * q3));
}

void attitude_init(attitude_t *a, float kp, float ki)
{
    if (a == 0) return;
    a->kp = kp;
    a->ki = ki;
    attitude_reset(a);
    a->inited = 1;
}

void attitude_reset(attitude_t *a)
{
    if (a == 0) return;
    a->q[0] = 1.0f; a->q[1] = 0.0f; a->q[2] = 0.0f; a->q[3] = 0.0f;
    a->integral[0] = 0.0f;
    a->integral[1] = 0.0f;
    a->integral[2] = 0.0f;
    a->roll  = 0.0f;
    a->pitch = 0.0f;
    a->yaw   = 0.0f;
}

void attitude_update(attitude_t *a,
                     float gx, float gy, float gz,
                     float ax, float ay, float az,
                     float dt)
{
    if (a == 0 || !a->inited) return;
    if (dt < ATT_DT_MIN_S || dt > ATT_DT_MAX_S) return;

    /* (1) normalize accel; skip correction when the magnitude is implausible */
    float n = sqrtf(ax * ax + ay * ay + az * az);
    if (n < 0.001f) return;
    float use_acc = 1.0f;
    if (n < 0.3f || n > 3.0f) use_acc = 0.0f;
    float axn = ax / n, ayn = ay / n, azn = az / n;
    /* (2) predicted gravity direction in the body frame */
    float q0 = a->q[0], q1 = a->q[1], q2 = a->q[2], q3 = a->q[3];
    float vx = 2.0f * (q1 * q3 - q0 * q2);
    float vy = 2.0f * (q0 * q1 + q2 * q3);
    float vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;
    /* (3) error = measured x predicted */
    float ex = 0.0f, ey = 0.0f, ez = 0.0f;
    if (use_acc > 0.5f) {
        ex = ayn * vz - azn * vy;
        ey = azn * vx - axn * vz;
        ez = axn * vy - ayn * vx;
    }
    /* (4) integrate the error (gyro bias estimate), clamped */
    a->integral[0] += ex * dt;
    a->integral[1] += ey * dt;
    a->integral[2] += ez * dt;

    for (int i = 0; i < 3; i++) {
        if (a->integral[i] >  ATT_INTEGRAL_MAX) a->integral[i] =  ATT_INTEGRAL_MAX;
        if (a->integral[i] < -ATT_INTEGRAL_MAX) a->integral[i] = -ATT_INTEGRAL_MAX;
    }
    /* (5) corrected angular rate */
    float wx = gx + a->kp * ex + a->ki * a->integral[0];
    float wy = gy + a->kp * ey + a->ki * a->integral[1];
    float wz = gz + a->kp * ez + a->ki * a->integral[2];
    /* (6) qdot = 0.5 * q (x) [0, w] */
    float dq0 = 0.5f * (-q1 * wx - q2 * wy - q3 * wz);
    float dq1 = 0.5f * ( q0 * wx + q2 * wz - q3 * wy);
    float dq2 = 0.5f * ( q0 * wy - q1 * wz + q3 * wx);
    float dq3 = 0.5f * ( q0 * wz + q1 * wy - q2 * wx);
    q0 += dq0 * dt;
    q1 += dq1 * dt;
    q2 += dq2 * dt;
    q3 += dq3 * dt;
    /* (7) normalize */
    float qn = sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    if (qn < 1e-6f) return;
    a->q[0] = q0 / qn;
    a->q[1] = q1 / qn;
    a->q[2] = q2 / qn;
    a->q[3] = q3 / qn;
    /* (8) refresh cached euler angles */
    attitude_update_euler(a);
}

void attitude_get_euler(const attitude_t *a, float *roll, float *pitch, float *yaw)
{
    if (a == 0) return;
    if (roll)  *roll  = a->roll;
    if (pitch) *pitch = a->pitch;
    if (yaw)   *yaw   = a->yaw;
}
