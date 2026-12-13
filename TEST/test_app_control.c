//
// Host unit test for the application control state machine.
// Pure logic: no HAL, no RTOS.
//
#include <stdio.h>
#include "app_control.h"

static int g_total = 0, g_fail = 0;

static void check_int(const char *name, long got, long want)
{
    g_total++;
    if (got != want) { printf("[FAIL] %-36s got=%ld want=%ld\n", name, got, want); g_fail++; }
    else             { printf("[ OK ] %-36s got=%ld\n", name, got); }
}

static void check_close(const char *name, float got, float want)
{
    float d = got - want;
    if (d < 0) d = -d;
    g_total++;
    if (d > 0.01f) { printf("[FAIL] %-36s got=%.2f want=%.2f\n", name, got, want); g_fail++; }
    else           { printf("[ OK ] %-36s got=%.2f\n", name, got); }
}

/* one step helper: run the state machine once */
static void step(app_control_t *ac, app_cmd_t *cmd, app_fb_t *fb, app_out_t *out)
{
    APP_Control_Step(ac, cmd, fb, 0.01f, out);
}

static void set_ok(app_cmd_t *cmd, app_fb_t *fb)
{
    cmd->target_rpm = 100.0f;
    cmd->enable     = false;
    cmd->alive      = true;
    fb->rpm          = 0.0f;
    fb->motor_online = true;
    fb->over_temp    = false;
}

/* 1) power-on: first step moves INIT -> IDLE, no output */
static void test_power_on(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);

    step(&ac, &cmd, &fb, &out);
    check_int("power-on: state=IDLE",   ac.state, APP_IDLE);
    check_int("power-on: out state",    out.state, APP_IDLE);
    check_int("power-on: pid_enable",   out.pid_enable, false);
    check_close("power-on: target=0",   out.target_rpm, 0.0f);
}

/* 2) enable already high at boot must NOT start the motor */
static void test_no_start_without_edge(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    cmd.enable = true;                 /* 上电就在使能位 */

    step(&ac, &cmd, &fb, &out);        /* INIT -> IDLE */
    step(&ac, &cmd, &fb, &out);        /* IDLE 且 enable 已是 1 → 不应启动 */

    check_int("no edge: stays IDLE", ac.state, APP_IDLE);
    check_int("no edge: pid off",    out.pid_enable, false);
}

/* 3) rising edge of enable starts the loop */
static void test_enable_edge_starts(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);

    step(&ac, &cmd, &fb, &out);        /* INIT -> IDLE */
    cmd.enable = true;
    step(&ac, &cmd, &fb, &out);        /* 上升沿 -> RUN */

    check_int("edge: state=RUN",   ac.state, APP_RUN);
    check_int("edge: out state",   out.state, APP_RUN);
    check_int("edge: pid on",      out.pid_enable, true);
    check_close("edge: target",    out.target_rpm, 100.0f);
}

/* 4) releasing enable stops the loop */
static void test_release_stops(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true;  step(&ac, &cmd, &fb, &out);   /* RUN */
    cmd.enable = false; step(&ac, &cmd, &fb, &out);   /* 松开 -> IDLE */

    check_int("release: state=IDLE", ac.state, APP_IDLE);
    check_int("release: pid off",    out.pid_enable, false);
    check_close("release: target=0", out.target_rpm, 0.0f);
}

/* 5) command source lost while RUN -> FAULT */
static void test_cmd_lost_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);   /* RUN */

    cmd.alive = false;
    step(&ac, &cmd, &fb, &out);

    check_int("cmd lost: state=FAULT", ac.state, APP_FAULT);
    check_int("cmd lost: reason bit",  (out.fault_reason & APP_FAULT_CMD_LOST) != 0, 1);
    check_int("cmd lost: pid off",     out.pid_enable, false);
    check_close("cmd lost: target=0",  out.target_rpm, 0.0f);
}

/* 6) motor feedback lost while RUN -> FAULT */
static void test_motor_lost_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);   /* RUN */

    fb.motor_online = false;
    step(&ac, &cmd, &fb, &out);

    check_int("motor lost: state=FAULT", ac.state, APP_FAULT);
    check_int("motor lost: reason bit",  (out.fault_reason & APP_FAULT_MOTOR_LOST) != 0, 1);
}

/* 7) over temperature -> FAULT */
static void test_over_temp_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    fb.over_temp = true;

    step(&ac, &cmd, &fb, &out);        /* INIT -> IDLE */
    step(&ac, &cmd, &fb, &out);        /* IDLE + fault -> FAULT */

    check_int("over temp: state=FAULT", ac.state, APP_FAULT);
    check_int("over temp: reason bit",  (out.fault_reason & APP_FAULT_OVER_TEMP) != 0, 1);
}

/* 8) FAULT latches: clearing the fault alone must not resume */
static void test_fault_latched(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);   /* RUN */
    cmd.alive = false; step(&ac, &cmd, &fb, &out);   /* FAULT */

    cmd.alive = true;                              /* 故障消失，但使能仍是 1 */
    step(&ac, &cmd, &fb, &out);
    step(&ac, &cmd, &fb, &out);

    check_int("latched: stays FAULT", ac.state, APP_FAULT);
    check_int("latched: pid off",     out.pid_enable, false);
}

/* 9) FAULT -> release enable -> press again -> RUN */
static void test_fault_recover(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);   /* RUN */
    cmd.alive = false; step(&ac, &cmd, &fb, &out);   /* FAULT */

    cmd.alive  = true;
    cmd.enable = false; step(&ac, &cmd, &fb, &out);  /* 松开 */
    cmd.enable = true;  step(&ac, &cmd, &fb, &out);  /* 重新按下 */

    check_int("recover: state=RUN", ac.state, APP_RUN);
    check_int("recover: pid on",    out.pid_enable, true);
}

int main(void)
{
    test_power_on();
    test_no_start_without_edge();
    test_enable_edge_starts();
    test_release_stops();
    test_cmd_lost_fault();
    test_motor_lost_fault();
    test_over_temp_fault();
    test_fault_latched();
    test_fault_recover();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
