#include <stdio.h>
#include "app_safety.h"

static int g_total = 0, g_fail = 0;

static void check_int(const char *name, long got, long want)
{
    g_total++;
    if (got != want) {
        printf("[FAIL] %-36s got=%ld want=%ld\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-36s got=%ld\n", name, got);
    }
}

static app_safety_in_t make_ok(void)
{
    app_safety_in_t in;
    in.enable_req = false;
    in.estop = false;
    in.cmd_online = true;
    in.motor_online = true;
    in.over_temp = false;
    return in;
}

static void run_step(app_safety_t *s, app_safety_in_t *in, app_safety_out_t *out)
{
    APP_Safety_Step(s, in, 0.01f, out);
}

static void goto_run(app_safety_t *s, app_safety_in_t *in, app_safety_out_t *out)
{
    run_step(s, in, out);              // INIT -> IDLE
    in->enable_req = true;
    run_step(s, in, out);              // IDLE -> RUN
}

static void test_init_and_enable_edge(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    check_int("init: state=INIT", s.state, APP_INIT);
    run_step(&s, &in, &out);
    check_int("power-on: IDLE", out.state, APP_IDLE);
    check_int("power-on: no output", out.output_enable, false);

    in.enable_req = true;
    run_step(&s, &in, &out);
    check_int("edge: RUN", out.state, APP_RUN);
    check_int("edge: output", out.output_enable, true);

    in.enable_req = false;
    run_step(&s, &in, &out);
    check_int("release: IDLE", out.state, APP_IDLE);
    check_int("release: no output", out.output_enable, false);
}

static void test_no_start_without_edge(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    in.enable_req = true;
    run_step(&s, &in, &out);           // INIT -> IDLE, 记录 enable_prev
    run_step(&s, &in, &out);           // 没有新的上升沿
    check_int("no edge: stays IDLE", out.state, APP_IDLE);
    check_int("no edge: no output", out.output_enable, false);
}

static void test_init_fault(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    in.cmd_online = false;
    run_step(&s, &in, &out);
    check_int("init fault: FAULT", out.state, APP_FAULT);
    check_int("init fault: bit", out.fault_reason, APP_FAULT_CMD_LOST);
    check_int("init fault: no output", out.output_enable, false);
}

static void test_fault_bits_combine(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    in.cmd_online = false;
    in.motor_online = false;
    in.over_temp = true;
    in.estop = true;
    run_step(&s, &in, &out);
    check_int("fault combine: FAULT", out.state, APP_FAULT);
    check_int("fault combine: bits",
              out.fault_reason,
              APP_FAULT_CMD_LOST | APP_FAULT_MOTOR_LOST |
              APP_FAULT_OVER_TEMP | APP_FAULT_ESTOP);
}

static void test_fault_latch_and_recover(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    goto_run(&s, &in, &out);
    check_int("latch: started", out.state, APP_RUN);

    in.motor_online = false;
    run_step(&s, &in, &out);
    check_int("motor lost: FAULT", out.state, APP_FAULT);
    check_int("motor lost: bit", out.fault_reason, APP_FAULT_MOTOR_LOST);

    in.motor_online = true;             // 故障消失，但使能仍为高
    run_step(&s, &in, &out);
    check_int("fault clear: still FAULT", out.state, APP_FAULT);

    in.enable_req = false;              // 先松开使能
    run_step(&s, &in, &out);
    check_int("fault recover: still FAULT", out.state, APP_FAULT);

    in.enable_req = true;               // 再产生新的上升沿
    run_step(&s, &in, &out);
    check_int("fault recover: RUN", out.state, APP_RUN);
    check_int("fault recover: output", out.output_enable, true);
}

static void test_estop(void)
{
    app_safety_t s;
    app_safety_in_t in = make_ok();
    app_safety_out_t out;

    APP_Safety_Init(&s);
    in.enable_req = true;
    run_step(&s, &in, &out);
    in.estop = true;
    run_step(&s, &in, &out);
    check_int("estop: FAULT", out.state, APP_FAULT);
    check_int("estop: bit", out.fault_reason, APP_FAULT_ESTOP);
    check_int("estop: no output", out.output_enable, false);
    run_step(&s, &in, &out);
    check_int("estop: latched", out.state, APP_FAULT);
}

int main(void)
{
    test_init_and_enable_edge();
    test_no_start_without_edge();
    test_init_fault();
    test_fault_bits_combine();
    test_fault_latch_and_recover();
    test_estop();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
