//
// GM6020 椹卞姩鐨勪富鏈哄崟娴?瑙ｆ瀽, 闄愬箙, 缁勫抚).
//
#include <stdio.h>
#include "gm6020.h"

static int g_total = 0, g_fail = 0;

static void check_int(const char *name, long got, long want)
{
    g_total++;
    if (got != want) {
        printf("[FAIL] %-30s got=%ld want=%ld\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-30s got=%ld\n", name, got);
    }
}

static void check_close(const char *name, float got, float want)
{
    float d = got - want;
    if (d < 0) d = -d;
    g_total++;
    if (d > 0.01f) {
        printf("[FAIL] %-30s got=%.3f want=%.3f\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-30s got=%.3f\n", name, got);
    }
}

/* 鍙嶉甯? 0x204 + id, 澶х瀛楁 */
static void test_parse(void)
{
    GM6020_t m;
    GM6020_Init(&m, 1);

    /* 瑙掑害=0x1F40=8000, 杞€?0xFF9C=-100,
       鐢垫祦=0x0064=100, 娓╁害=25 */
    uint8_t d[8] = {0x1F, 0x40, 0xFF, 0x9C, 0x00, 0x64, 25, 0};

    check_int("parse: matched",      GM6020_ParseFrame(&m, 0x205, d, 8), 1);
    check_int("parse: angle",        m.feedback.angle, 8000);
    check_int("parse: speed",        m.feedback.speed, -100);
    check_int("parse: current",      m.feedback.current, 100);
    check_int("parse: temperature",  m.feedback.temperature, 25);
    check_int("parse: wrong id",     GM6020_ParseFrame(&m, 0x206, d, 8), 0);
    check_int("parse: short frame",  GM6020_ParseFrame(&m, 0x205, d, 7), 0);
}

/* 鎸囦护闄愬箙鍒?+-16384 */
static void test_clamp(void)
{
    GM6020_t m;
    GM6020_Init(&m, 1);

    GM6020_SetCurrent(&m, 20000);
    check_int("clamp: high", m.target_current, 16384);

    GM6020_SetCurrent(&m, -20000);
    check_int("clamp: low",  m.target_current, -16384);

    GM6020_SetCurrent(&m, 500);
    check_int("clamp: pass", m.target_current, 500);
}

/* 绗?缁?ID 1..4 浣跨敤 CAN ID 0x1FE */
static void test_pack_group0(void)
{
    GM6020_t m1, m3;
    GM6020_Init(&m1, 1);
    GM6020_Init(&m3, 3);
    GM6020_SetCurrent(&m1, 100);      /* 0x0064 */
    GM6020_SetCurrent(&m3, -1000);    /* 0xFC18 */

    const GM6020_t *motors[] = {&m1, &m3};
    uint32_t id = 0;
    uint8_t  d[8];

    check_int("g0: filled", GM6020_PackFrame(motors, 2, 0, &id, d), 1);
    check_int("g0: can_id", id, 0x1FE);
    check_int("g0: m1 high", d[0], 0x00);
    check_int("g0: m1 low",  d[1], 0x64);
    check_int("g0: m3 high", d[4], 0xFC);
    check_int("g0: m3 low",  d[5], 0x18);
    check_int("g0: empty 2", d[2], 0);
    check_int("g0: empty 3", d[3], 0);
}

/* 绗?缁?ID 5..7 浣跨敤 CAN ID 0x2FE */
static void test_pack_group1(void)
{
    GM6020_t m6;
    GM6020_Init(&m6, 6);
    GM6020_SetCurrent(&m6, 500);      /* 0x01F4 */

    const GM6020_t *motors[] = {&m6};
    uint32_t id = 0;
    uint8_t  d[8];

    check_int("g1: filled", GM6020_PackFrame(motors, 1, 1, &id, d), 1);
    check_int("g1: can_id", id, 0x2FE);
    check_int("g1: high",   d[2], 0x01);
    check_int("g1: low",    d[3], 0xF4);
}

/* 涓嶅睘浜庢湰缁勭殑鐢垫満琚烦杩?*/
static void test_group_filter(void)
{
    GM6020_t m6;
    GM6020_Init(&m6, 6);

    const GM6020_t *motors[] = {&m6};
    uint32_t id = 0;
    uint8_t  d[8];

    check_int("g0 skips id6", GM6020_PackFrame(motors, 1, 0, &id, d), 0);
    check_int("empty list",   GM6020_PackFrame(motors, 0, 0, &id, d), 0);
}

/* 瑙掑害鎹㈢畻: 0~8191 -> 0~360掳 */
static void test_angle_to_deg(void)
{
    check_close("deg: 0",    GM6020_AngleToDeg(0),    0.0f);
    check_close("deg: 2048", GM6020_AngleToDeg(2048), 90.0f);
    check_close("deg: 4096", GM6020_AngleToDeg(4096), 180.0f);
    check_close("deg: 8191", GM6020_AngleToDeg(8191), 359.956f);
}

/* 鍗风粫: 瑙掑害宸蛋鏈€鐭矾寰?(-180, 180] */
static void test_angle_diff(void)
{
    check_close("diff: 10/350", GM6020_AngleDiffDeg(10.0f, 350.0f),  20.0f);
    check_close("diff: 350/10", GM6020_AngleDiffDeg(350.0f, 10.0f), -20.0f);
    check_close("diff: 1/359",  GM6020_AngleDiffDeg(1.0f, 359.0f),    2.0f);
    check_close("diff: 359/1",  GM6020_AngleDiffDeg(359.0f, 1.0f),   -2.0f);
    check_close("diff: same",   GM6020_AngleDiffDeg(90.0f, 90.0f),    0.0f);
    check_close("diff: +180",   GM6020_AngleDiffDeg(180.0f, 0.0f),  180.0f);
}

int main(void)
{
    test_parse();
    test_clamp();
    test_pack_group0();
    test_pack_group1();
    test_group_filter();
    test_angle_to_deg();
    test_angle_diff();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}

