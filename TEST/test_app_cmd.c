//遥控转指令测试
//按现在这支遥控的实测映射: 右拨杆上2中3下1 左拨杆不用 速度用ch3
#include <stdio.h>
#include "app_cmd.h"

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

static void set_rc(Remote_t *rc)
{
    for (int i = 0; i < 4; i++) rc->ch[i] = REMOTE_CH_CENTER;
    rc->sw = 2;
    rc->online = true;
    rc->last_update_tick = 0;
}

static void test_null_rc(void)
{
    app_cmd_t cmd;
    App_CmdFromRemote(NULL, &cmd);

    check_close("null: target_rpm=0", cmd.target_rpm, 0.0f);
    check_int("null: enable=0", cmd.enable, false);
    check_int("null: alive=0", cmd.alive, false);
    check_int("null: mode=SPEED", cmd.mode, APP_MODE_SPEED);
}

static void test_null_cmd(void)
{
    Remote_t rc; set_rc(&rc);
    App_CmdFromRemote(&rc, NULL);
    g_total++;
    printf("[ OK ] %-36s (no crash)\n", "null cmd: no crash");
}

static void test_channels(void)
{
    Remote_t rc; app_cmd_t cmd;
    set_rc(&rc);
    rc.ch[3] = 1684;
    rc.ch[2] = 364;
    App_CmdFromRemote(&rc, &cmd);

    check_close("ch3+: rpm=+400", cmd.target_rpm, 400.0f);

    rc.ch[3] = 364;
    rc.ch[2] = 1684;
    App_CmdFromRemote(&rc, &cmd);

    check_close("ch3-: rpm=-400", cmd.target_rpm, -400.0f);
}

static void test_center_deadzone_clamp(void)
{
    Remote_t rc; app_cmd_t cmd;
    set_rc(&rc);

    rc.ch[3] = REMOTE_CH_CENTER;
    App_CmdFromRemote(&rc, &cmd);
    check_close("center: rpm=0", cmd.target_rpm, 0.0f);

    rc.ch[3] = REMOTE_CH_CENTER + 10;
    App_CmdFromRemote(&rc, &cmd);
    check_close("deadzone: rpm=0", cmd.target_rpm, 0.0f);

    rc.ch[3] = 694;
    App_CmdFromRemote(&rc, &cmd);
    check_close("half: rpm=-200", cmd.target_rpm, -200.0f);

    rc.ch[3] = 1848;
    App_CmdFromRemote(&rc, &cmd);
    check_close("clamp max: rpm=400", cmd.target_rpm, 400.0f);

    rc.ch[3] = 200;
    App_CmdFromRemote(&rc, &cmd);
    check_close("clamp min: rpm=-400", cmd.target_rpm, -400.0f);
}

static void test_enable(void)
{
    Remote_t rc; app_cmd_t cmd;
    set_rc(&rc);

    rc.sw = 2;
    App_CmdFromRemote(&rc, &cmd);
    check_int("enable: sw=2 -> true", cmd.enable, true);

    rc.sw = 3;
    App_CmdFromRemote(&rc, &cmd);
    check_int("enable: sw=3 -> true", cmd.enable, true);

    rc.sw = 1;
    App_CmdFromRemote(&rc, &cmd);
    check_int("enable: sw=1 -> false", cmd.enable, false);

    rc.sw = 0;
    App_CmdFromRemote(&rc, &cmd);
    check_int("enable: sw=0 -> false", cmd.enable, false);

}

static void test_mode(void)
{
    Remote_t rc; app_cmd_t cmd;
    set_rc(&rc);

    rc.sw = 2;
    App_CmdFromRemote(&rc, &cmd);
    check_int("mode: sw=2 -> SPEED", cmd.mode, APP_MODE_SPEED);

    rc.sw = 3;
    App_CmdFromRemote(&rc, &cmd);
    check_int("mode: sw=3 -> SPEED", cmd.mode, APP_MODE_SPEED);

    rc.sw = 1;
    App_CmdFromRemote(&rc, &cmd);
    check_int("mode: sw=1 -> SPEED", cmd.mode, APP_MODE_SPEED);

    rc.sw = 0;
    App_CmdFromRemote(&rc, &cmd);
    check_int("mode: sw=0 -> ESTOP", cmd.mode, APP_MODE_ESTOP);

}

static void test_online(void)
{
    Remote_t rc; app_cmd_t cmd;
    set_rc(&rc);

    rc.online = true;
    App_CmdFromRemote(&rc, &cmd);
    check_int("online true: alive", cmd.alive, true);

    rc.online = false;
    App_CmdFromRemote(&rc, &cmd);
    check_int("online false: alive", cmd.alive, false);
}

int main(void)
{
    test_null_rc();
    test_null_cmd();
    test_channels();
    test_center_deadzone_clamp();
    test_enable();
    test_mode();
    test_online();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
