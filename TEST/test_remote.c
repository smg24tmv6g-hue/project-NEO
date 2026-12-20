//
// DBUS 遥控解包的主机单测.
// 用位打包辅助函数合成帧(无需硬件).
//
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "remote.h"

static int g_total = 0, g_fail = 0;

static void check_int(const char *name, long got, long want)
{
    g_total++;
    if (got != want) { printf("[FAIL] %-34s got=%ld want=%ld\n", name, got, want); g_fail++; }
    else             { printf("[ OK ] %-34s got=%ld\n", name, got); }
}

static void check_bool(const char *name, bool got, bool want)
{
    g_total++;
    if (got != want) { printf("[FAIL] %-34s got=%d want=%d\n", name, (int)got, (int)want); g_fail++; }
    else             { printf("[ OK ] %-34s got=%d\n", name, (int)got); }
}

static void check_close(const char *name, float got, float want)
{
    g_total++;
    if (fabsf(got - want) > 0.01f) { printf("[FAIL] %-34s got=%.3f want=%.3f\n", name, got, want); g_fail++; }
    else                           { printf("[ OK ] %-34s got=%.3f\n", name, got); }
}

/* 把 ch0..ch3(11位, 低位在前) + 拨杆 + 拨轮 打包成一个18字节帧 */
static void make_frame(uint8_t *b, int c0, int c1, int c2, int c3,
                       int s1, int s2, int dial)
{
    memset(b, 0, REMOTE_FRAME_LEN);

    unsigned long long bits = 0;
    bits |= (unsigned long long)(c0 & 0x7FF);
    bits |= (unsigned long long)(c1 & 0x7FF) << 11;
    bits |= (unsigned long long)(c2 & 0x7FF) << 22;
    bits |= (unsigned long long)(c3 & 0x7FF) << 33;
    for (int i = 0; i < 6; i++) b[i] = (uint8_t)((bits >> (8 * i)) & 0xFF);

    b[5] = (uint8_t)((b[5] & 0x0F) | ((s1 & 3) << 4) | ((s2 & 3) << 6));

    b[16] = (uint8_t)(dial & 0xFF);
    b[17] = (uint8_t)((dial >> 8) & 0xFF);
}

static void test_center(void)
{
    uint8_t b[REMOTE_FRAME_LEN];
    Remote_t r;

    make_frame(b, 1024, 1024, 1024, 1024, 2, 1, 0);
    check_bool("decode: center frame", Remote_Decode(b, REMOTE_FRAME_LEN, &r), true);
    check_int("center: ch0", r.ch[0], 1024);
    check_int("center: ch3", r.ch[3], 1024);
    check_int("center: sw0", r.sw[0], 2);
    check_int("center: sw1", r.sw[1], 1);
}

static void test_extremes(void)
{
    uint8_t b[REMOTE_FRAME_LEN];
    Remote_t r;

    make_frame(b, 364, 1684, 364, 1684, 1, 3, 0);
    check_bool("decode: extreme frame", Remote_Decode(b, REMOTE_FRAME_LEN, &r), true);
    check_int("extreme: ch0", r.ch[0], 364);
    check_int("extreme: ch1", r.ch[1], 1684);
    check_int("extreme: sw0", r.sw[0], 1);
    check_int("extreme: sw1", r.sw[1], 3);
}

/* 未配对/断线的接收机会发垃圾: 必须拒绝 */
static void test_garbage(void)
{
    uint8_t b[REMOTE_FRAME_LEN];
    Remote_t r;

    memset(b, 0x00, sizeof(b));
    check_bool("reject: all zero", Remote_Decode(b, REMOTE_FRAME_LEN, &r), false);

    memset(b, 0xFF, sizeof(b));
    check_bool("reject: all ones", Remote_Decode(b, REMOTE_FRAME_LEN, &r), false);

    make_frame(b, 1024, 1024, 1024, 1024, 0, 1, 0);   /* 右拨杆字段 == 0 非法 */
    check_bool("reject: sw0 0", Remote_Decode(b, REMOTE_FRAME_LEN, &r), false);

    /* 实测左拨杆下 = sw[1]=0，是正常关闭值，应接受 */
    make_frame(b, 1024, 1024, 1024, 1024, 2, 0, 0);
    check_bool("decode: sw1 0 allowed", Remote_Decode(b, REMOTE_FRAME_LEN, &r), true);
    check_int("sw1: 0 value", r.sw[1], 0);
}

/* 拨轮是完整16位, 不能被掩成11位 */
static void test_dial(void)
{
    uint8_t b[REMOTE_FRAME_LEN];
    Remote_t r;

    make_frame(b, 1024, 1024, 1024, 1024, 2, 2, 3000);
    check_bool("decode: dial frame", Remote_Decode(b, REMOTE_FRAME_LEN, &r), true);
    check_int("dial: 3000 preserved", r.ch[4], 3000);
}

static void test_normalize(void)
{
    check_close("norm: center",     Remote_Normalize(1024), 0.0f);
    check_close("norm: deadzone",   Remote_Normalize(1030), 0.0f);
    check_close("norm: min",        Remote_Normalize(364),  -1.0f);
    check_close("norm: max",        Remote_Normalize(1684),  1.0f);
    check_close("norm: clamp",      Remote_Normalize(2000),  1.0f);
}

int main(void)
{
    test_center();
    test_extremes();
    test_garbage();
    test_dial();
    test_normalize();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
