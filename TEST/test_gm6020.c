//
// Host unit test for the GM6020 driver (parsing, clamping, frame packing).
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

/* feedback frame: 0x204 + id, big endian fields */
static void test_parse(void)
{
    GM6020_t m;
    GM6020_Init(&m, 1);

    /* angle = 0x1F40 = 8000, speed = 0xFF9C = -100,
       current = 0x0064 = 100, temp = 25 */
    uint8_t d[8] = {0x1F, 0x40, 0xFF, 0x9C, 0x00, 0x64, 25, 0};

    check_int("parse: matched",      GM6020_ParseFrame(&m, 0x205, d, 8), 1);
    check_int("parse: angle",        m.feedback.angle, 8000);
    check_int("parse: speed",        m.feedback.speed, -100);
    check_int("parse: current",      m.feedback.current, 100);
    check_int("parse: temperature",  m.feedback.temperature, 25);
    check_int("parse: wrong id",     GM6020_ParseFrame(&m, 0x206, d, 8), 0);
    check_int("parse: short frame",  GM6020_ParseFrame(&m, 0x205, d, 7), 0);
}

/* command clamping to +-16384 */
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

/* group 0 has IDs 1..4 on CAN ID 0x1FE */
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

/* group 1 has IDs 5..7 on CAN ID 0x2FE */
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

/* motors that do not belong to the requested group are skipped */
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

int main(void)
{
    test_parse();
    test_clamp();
    test_pack_group0();
    test_pack_group1();
    test_group_filter();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
