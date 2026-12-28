//状态机测试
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

static void step(app_control_t *ac, app_cmd_t *cmd, app_fb_t *fb, app_out_t *out)
{
    APP_Control_Step(ac, cmd, fb, 0.01f, out);
}

static void set_ok(app_cmd_t *cmd, app_fb_t *fb)
{
    cmd->target_rpm = 100.0f;
    cmd->target_angle=0.0f;
    cmd->enable = false;
    cmd->mode = APP_MODE_SPEED;
    cmd->alive = true;
    fb->angle_deg = 0.0f;
    fb->rpm = 0.0f;
    fb->motor_online = true;
    fb->over_temp = false;
}

static void goto_run(app_control_t *ac, app_cmd_t *cmd, app_fb_t *fb, app_out_t *out)
{
    step(ac, cmd, fb, out);
    cmd->enable = true;
    step(ac, cmd, fb, out);
}

static void test_power_on(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);

    step(&ac, &cmd, &fb, &out);
    check_int("power-on: state=IDLE",   ac.safety.state, APP_IDLE);
    check_int("power-on: out state",    out.state, APP_IDLE);
    check_int("power-on: pid_enable",   out.pid_enable, false);
    check_close("power-on: target=0",   out.target_rpm, 0.0f);
}

static void test_no_start_without_edge(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    cmd.enable = true;

    step(&ac, &cmd, &fb, &out);
    step(&ac, &cmd, &fb, &out);

    check_int("no edge: stays IDLE", ac.safety.state, APP_IDLE);
    check_int("no edge: pid off",    out.pid_enable, false);
}

static void test_enable_edge_starts(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);

    step(&ac, &cmd, &fb, &out);
    cmd.enable = true;
    step(&ac, &cmd, &fb, &out);

    check_int("edge: state=RUN",   ac.safety.state, APP_RUN);
    check_int("edge: out state",   out.state, APP_RUN);
    check_int("edge: pid on",      out.pid_enable, true);
    check_close("edge: target",    out.target_rpm, 100.0f);
}

static void test_release_stops(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true;  step(&ac, &cmd, &fb, &out);
    cmd.enable = false; step(&ac, &cmd, &fb, &out);

    check_int("release: state=IDLE", ac.safety.state, APP_IDLE);
    check_int("release: pid off",    out.pid_enable, false);
    check_close("release: target=0", out.target_rpm, 0.0f);
}

static void test_cmd_lost_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);

    cmd.alive = false;
    step(&ac, &cmd, &fb, &out);

    check_int("cmd lost: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("cmd lost: reason bit",  (out.fault_reason & APP_FAULT_CMD_LOST) != 0, 1);
    check_int("cmd lost: pid off",     out.pid_enable, false);
    check_close("cmd lost: target=0",  out.target_rpm, 0.0f);
}

static void test_motor_lost_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);

    fb.motor_online = false;
    step(&ac, &cmd, &fb, &out);

    check_int("motor lost: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("motor lost: reason bit",  (out.fault_reason & APP_FAULT_MOTOR_LOST) != 0, 1);
}

static void test_over_temp_fault(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    fb.over_temp = true;

    step(&ac, &cmd, &fb, &out);
    step(&ac, &cmd, &fb, &out);

    check_int("over temp: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("over temp: reason bit",  (out.fault_reason & APP_FAULT_OVER_TEMP) != 0, 1);
}

static void test_fault_latched(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);
    cmd.alive = false; step(&ac, &cmd, &fb, &out);

    cmd.alive = true;
    step(&ac, &cmd, &fb, &out);
    step(&ac, &cmd, &fb, &out);

    check_int("latched: stays FAULT", ac.safety.state, APP_FAULT);
    check_int("latched: pid off",     out.pid_enable, false);
}

static void test_fault_recover(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac);
    set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);
    cmd.enable = true; step(&ac, &cmd, &fb, &out);
    cmd.alive = false; step(&ac, &cmd, &fb, &out);

    cmd.alive  = true;
    cmd.enable = false; step(&ac, &cmd, &fb, &out);
    cmd.enable = true;  step(&ac, &cmd, &fb, &out);

    check_int("recover: state=RUN", ac.safety.state, APP_RUN);
    check_int("recover: pid on",    out.pid_enable, true);
}

static void test_estop_in_run(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    cmd.mode = APP_MODE_ESTOP;
    step(&ac, &cmd, &fb, &out);

    check_int("estop run: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("estop run: fault bit", (out.fault_reason & APP_FAULT_ESTOP) != 0, 1);
    check_int("estop run: pid off",    out.pid_enable, false);
}

static void test_estop_in_idle(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);

    cmd.mode = APP_MODE_ESTOP;
    step(&ac, &cmd, &fb, &out);

    check_int("estop idle: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("estop idle: fault bit", (out.fault_reason & APP_FAULT_ESTOP) != 0, 1);
}

static void test_estop_latched(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);
    cmd.mode = APP_MODE_ESTOP; step(&ac, &cmd, &fb, &out);

    cmd.mode = APP_MODE_SPEED;
    step(&ac, &cmd, &fb, &out);
    step(&ac, &cmd, &fb, &out);

    check_int("estop latched: stays FAULT", ac.safety.state, APP_FAULT);
    check_int("estop latched: pid off",     out.pid_enable, false);
}

static void test_estop_recover(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);
    cmd.mode = APP_MODE_ESTOP; step(&ac, &cmd, &fb, &out);

    cmd.mode   = APP_MODE_SPEED;
    cmd.enable = false; step(&ac, &cmd, &fb, &out);
    cmd.enable = true;  step(&ac, &cmd, &fb, &out);

    check_int("estop recover: state=RUN", ac.safety.state, APP_RUN);
    check_int("estop recover: pid on",    out.pid_enable, true);
}

static void test_mode_switch_bumpless(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    fb.angle_deg    = 12.5f;
    cmd.mode        = APP_MODE_POSITION;
    cmd.target_angle = 50.0f;
    step(&ac, &cmd, &fb, &out);

    check_close("switch: target=angle", out.target_angle, 12.5f);
    check_int("switch: mode",           out.mode, APP_MODE_POSITION);
    check_int("switch: pid on",         out.pid_enable, true);

    step(&ac, &cmd, &fb, &out);
    check_close("next: target=ref+50",  out.target_angle, 62.5f);
}

static void test_position_clamp(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    cmd.mode = APP_MODE_POSITION;
    step(&ac, &cmd, &fb, &out);

    cmd.target_angle = 100.0f;
    step(&ac, &cmd, &fb, &out);
    check_close("clamp: +100 -> 80", out.target_angle, 80.0f);

    cmd.target_angle = -100.0f;
    step(&ac, &cmd, &fb, &out);
    check_close("clamp: -100 -> -80", out.target_angle, -80.0f);
}

static void test_position_enter_run(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    step(&ac, &cmd, &fb, &out);

    fb.angle_deg     = 7.5f;
    cmd.mode         = APP_MODE_POSITION;
    cmd.target_angle = 30.0f;
    cmd.enable       = true;
    step(&ac, &cmd, &fb, &out);

    check_int("enter pos: state=RUN",    ac.safety.state, APP_RUN);
    check_close("enter pos: target=angle", out.target_angle, 7.5f);

    step(&ac, &cmd, &fb, &out);
    check_close("enter pos: next target=ref+30", out.target_angle, 37.5f);
}

static void test_mode_speed_output(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    cmd.target_rpm = 150.0f;
    step(&ac, &cmd, &fb, &out);

    check_close("speed: target_rpm", out.target_rpm, 150.0f);
    check_int("speed: mode=SPEED",   out.mode, APP_MODE_SPEED);
    check_int("speed: pid on",       out.pid_enable, true);
}

static void test_idle_no_output(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    fb.angle_deg = 25.0f;
    step(&ac, &cmd, &fb, &out);

    check_int("idle: pid off",       out.pid_enable, false);
    check_close("idle: target_rpm=0", out.target_rpm, 0.0f);
    check_close("idle: target_angle=angle", out.target_angle, 25.0f);
}

static void test_fault_bits_combine(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    cmd.mode  = APP_MODE_ESTOP;
    cmd.alive = false;
    step(&ac, &cmd, &fb, &out);

    check_int("fault combine: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("fault combine: bits",
              out.fault_reason & (APP_FAULT_ESTOP | APP_FAULT_CMD_LOST),
              APP_FAULT_ESTOP | APP_FAULT_CMD_LOST);
}

static void test_position_relative_ref(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    goto_run(&ac, &cmd, &fb, &out);

    fb.angle_deg = 152.4f;
    cmd.mode = APP_MODE_POSITION;
    cmd.target_angle = 0.0f;
    step(&ac, &cmd, &fb, &out);
    check_close("ref: entry no jump", out.target_angle, 152.4f);

    cmd.target_angle = 100.0f;
    step(&ac, &cmd, &fb, &out);
    check_close("ref: +100 -> +80", out.target_angle, 152.4f + 80.0f);

    cmd.target_angle = -100.0f;
    step(&ac, &cmd, &fb, &out);
    check_close("ref: -100 -> -80", out.target_angle, 152.4f - 80.0f);
}

static void test_init_estop(void)
{
    app_control_t ac; app_cmd_t cmd; app_fb_t fb; app_out_t out;
    APP_Control_Init(&ac); set_ok(&cmd, &fb);
    cmd.mode = APP_MODE_ESTOP;
    step(&ac, &cmd, &fb, &out);

    check_int("init estop: state=FAULT", ac.safety.state, APP_FAULT);
    check_int("init estop: fault bit", (out.fault_reason & APP_FAULT_ESTOP) != 0, 1);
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
    test_estop_in_run();
    test_estop_in_idle();
    test_estop_latched();
    test_estop_recover();
    test_mode_switch_bumpless();
    test_position_clamp();
    test_position_enter_run();
    test_mode_speed_output();
    test_idle_no_output();
    test_fault_bits_combine();
    test_position_relative_ref();
    test_init_estop();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
