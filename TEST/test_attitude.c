//姿态测试
#include <stdio.h>
#include <math.h>
#include "attitude.h"

static int g_total = 0, g_fail = 0;
#define EPS 1e-2f

static void check_close(const char *name, float got, float want)
{
    g_total++;
    if (fabsf(got - want) > EPS) {
        printf("[FAIL] %-30s got=%.4f want=%.4f\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-30s got=%.4f\n", name, got);
    }
}

static void test_static_roll(void)
{
    attitude_t a;
    attitude_init(&a, 2.0f, 0.01f);

    float ax = 0.0f, ay = 0.5f, az = 0.8660254f;
    for (int i = 0; i < 400; i++)
        attitude_update(&a, 0, 0, 0, ax, ay, az, 0.01f);

    check_close("static roll=30deg", a.roll, 0.5235988f);
    check_close("static pitch=0",    a.pitch, 0.0f);
}

static void test_gyro_integration(void)
{
    attitude_t a;
    attitude_init(&a, 0.0f, 0.0f);

    for (int i = 0; i < 100; i++)
        attitude_update(&a, 1.0f, 0, 0, 0, 0, 1.0f, 0.01f);

    check_close("gyro integration 1rad", a.roll, 1.0f);
}

static void test_convergence(void)
{
    attitude_t a;
    attitude_init(&a, 1.5f, 0.01f);

    float ay = 0.8660254f, az = 0.5f;
    for (int i = 0; i < 300; i++)
        attitude_update(&a, 0, 0, 0, 0.0f, ay, az, 0.01f);

    check_close("converge to 60deg", a.roll, 1.0471976f);
}

static void test_quaternion_norm(void)
{
    attitude_t a;
    attitude_init(&a, 1.0f, 0.005f);

    unsigned int seed = 12345u;
    for (int i = 0; i < 10000; i++) {
        seed = seed * 1103515245u + 12345u;
        float gx = ((seed >> 16) & 0xFF) / 128.0f - 1.0f;
        float gy = ((seed >> 8)  & 0xFF) / 128.0f - 1.0f;
        float gz = ( seed        & 0xFF) / 128.0f - 1.0f;
        attitude_update(&a, gx, gy, gz, 0.0f, 0.0f, 1.0f, 0.002f);
    }

    float norm = sqrtf(a.q[0]*a.q[0] + a.q[1]*a.q[1] + a.q[2]*a.q[2] + a.q[3]*a.q[3]);
    check_close("quaternion norm ~1", norm, 1.0f);
}

static void test_yaw(void)
{
    attitude_t a;
    attitude_init(&a, 1.0f, 0.005f);

    for (int i = 0; i < 100; i++)
        attitude_update(&a, 0, 0, 0, 0, 0, 1.0f, 0.01f);
    check_close("yaw static ~0", a.yaw, 0.0f);

    attitude_reset(&a);
    for (int i = 0; i < 100; i++)
        attitude_update(&a, 0, 0, 0.1f, 0, 0, 1.0f, 0.01f);
    check_close("yaw rate 0.1rad/s -> 0.1", a.yaw, 0.1f);
}

static void test_reset(void)
{
    attitude_t a;
    attitude_init(&a, 1.0f, 0.005f);
    attitude_update(&a, 1.0f, 0, 0, 0, 0, 1.0f, 0.01f);

    attitude_reset(&a);

    check_close("reset q0",      a.q[0], 1.0f);
    check_close("reset integral",a.integral[0], 0.0f);
    check_close("reset roll",    a.roll, 0.0f);
    check_close("reset keeps kp",a.kp, 1.0f);
}

int main(void)
{
    test_static_roll();
    test_gyro_integration();
    test_convergence();
    test_quaternion_norm();
    test_yaw();
    test_reset();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
