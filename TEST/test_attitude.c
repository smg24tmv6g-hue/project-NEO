//
// Host unit test for the Mahony attitude component.
// Build & run:  ..\build_test.bat  (or the gcc line inside it)
//
#include <stdio.h>
#include <math.h>
#include "attitude.h"

static int g_total = 0, g_fail = 0;
#define EPS 1e-2f          /* ~0.6 degree */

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

/* 1) static tilt: roll = 30 deg -> accel = [0, sin30, cos30] */
static void test_static_roll(void)
{
    attitude_t a;
    attitude_init(&a, 2.0f, 0.01f);      /* kp=2 -> ~0.5 s time constant */

    float ax = 0.0f, ay = 0.5f, az = 0.8660254f;   /* roll = 30 deg */
    for (int i = 0; i < 400; i++)                  /* 4 s: error decays as exp(-kp*t) */
        attitude_update(&a, 0, 0, 0, ax, ay, az, 0.01f);

    check_close("static roll=30deg", a.roll, 0.5235988f);
    check_close("static pitch=0",    a.pitch, 0.0f);
}

/* 2) pure gyro integration (kp=ki=0): 1 rad/s for 1 s -> 1 rad */
static void test_gyro_integration(void)
{
    attitude_t a;
    attitude_init(&a, 0.0f, 0.0f);

    for (int i = 0; i < 100; i++)
        attitude_update(&a, 1.0f, 0, 0, 0, 0, 1.0f, 0.01f);

    check_close("gyro integration 1rad", a.roll, 1.0f);
}

/* 3) convergence from a wrong initial attitude: true roll = 60 deg */
static void test_convergence(void)
{
    attitude_t a;
    attitude_init(&a, 1.5f, 0.01f);

    float ay = 0.8660254f, az = 0.5f;              /* roll = 60 deg */
    for (int i = 0; i < 300; i++)
        attitude_update(&a, 0, 0, 0, 0.0f, ay, az, 0.01f);

    check_close("converge to 60deg", a.roll, 1.0471976f);
}

/* 4) quaternion norm stays ~1 over many random updates */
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

/* 5) yaw is not observable from gravity: static -> 0, gyro_z -> integrates */
static void test_yaw(void)
{
    attitude_t a;
    attitude_init(&a, 1.0f, 0.005f);

    for (int i = 0; i < 100; i++)
        attitude_update(&a, 0, 0, 0, 0, 0, 1.0f, 0.01f);
    check_close("yaw static ~0", a.yaw, 0.0f);

    attitude_reset(&a);                             /* keep kp/ki */
    for (int i = 0; i < 100; i++)
        attitude_update(&a, 0, 0, 0.1f, 0, 0, 1.0f, 0.01f);
    check_close("yaw rate 0.1rad/s -> 0.1", a.yaw, 0.1f);
}

/* 6) reset must clear state but keep parameters */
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
