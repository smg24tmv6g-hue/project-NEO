#include <stdio.h>
#include "motor.h"
#include "motor_gm6020.h"

static int g_total = 0, g_fail = 0;

static void check_int(const char *name, long got, long want)
{
    g_total++;
    if (got != want) {
        printf("[FAIL] %-28s got=%ld want=%ld\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-28s got=%ld\n", name, got);
    }
}

static void check_close(const char *name, float got, float want)
{
    float d = got - want;
    if (d < 0) d = -d;
    g_total++;
    if (d > 0.01f) {
        printf("[FAIL] %-28s got=%.3f want=%.3f\n", name, got, want);
        g_fail++;
    } else {
        printf("[ OK ] %-28s got=%.3f\n", name, got);
    }
}

typedef struct {
    int calls;
    uint32_t id;
    uint8_t data[8];
    uint8_t len;
} tx_capture_t;

static int tx_capture(uint32_t id, const uint8_t *data, uint8_t len, void *ctx)
{
    tx_capture_t *cap = (tx_capture_t *)ctx;
    cap->calls++;
    cap->id = id;
    cap->len = len;
    for (int i = 0; i < 8; i++) cap->data[i] = data[i];
    return 0;
}

static void test_set_current(void)
{
    motor_gm6020_t m;
    motor_gm6020_init(&m, 1);
    check_int("init: id", m.base.id, 1);
    check_int("init: gm id", m.gm6020.id, 1);
    check_int("init: ops", m.base.ops != NULL, 1);

    check_int("set: half", motor_set_current(&m.base, 0.5f), 0);
    check_int("set: half raw", m.gm6020.target_current, 8192);

    motor_set_current(&m.base, 2.0f);
    check_int("set: high clamp", m.gm6020.target_current, 16384);

    motor_set_current(&m.base, -2.0f);
    check_int("set: low clamp", m.gm6020.target_current, -16384);

    check_int("set: null", motor_set_current(NULL, 0.0f), -1);
}

static void test_feedback(void)
{
    motor_gm6020_t m;
    motor_gm6020_init(&m, 1);

    uint8_t d[8] = {0x10, 0x00, 0xFF, 0x9C, 0x20, 0x00, 25, 0};
    check_int("rx: matched", motor_on_can_rx(&m.base, 0x205, d, 8), 1);
    check_close("rx: angle", m.base.feedback.angle_deg, 180.0f);
    check_close("rx: speed", m.base.feedback.speed_rpm, -100.0f);
    check_close("rx: current", m.base.feedback.current_pu, 0.5f);
    check_close("rx: temp", m.base.feedback.temperature, 25.0f);

    check_int("rx: wrong id", motor_on_can_rx(&m.base, 0x206, d, 8), 0);
    check_int("rx: short", motor_on_can_rx(&m.base, 0x205, d, 7), 0);
}

static void test_rx_all(void)
{
    motor_gm6020_t m1, m2;
    motor_gm6020_init(&m1, 1);
    motor_gm6020_init(&m2, 2);
    motor_t *motors[] = {&m1.base, &m2.base};

    uint8_t d[8] = {0x10, 0x00, 0xFF, 0x9C, 0x20, 0x00, 25, 0};
    check_int("rx_all: hits", motor_rx_all(motors, 2, 0x205, d, 8, 1000U), 1);
    check_close("rx_all: m1 angle", m1.base.feedback.angle_deg, 180.0f);
    check_close("rx_all: m2 angle", m2.base.feedback.angle_deg, 0.0f);
    check_int("rx_all: m1 online", m1.base.online, true);
    check_int("rx_all: m1 tick", m1.base.last_rx_tick, 1000U);
    check_int("rx_all: m2 offline", m2.base.online, false);
}

static void test_tx(void)
{
    motor_gm6020_t m1, m2, m5;
    motor_gm6020_init(&m1, 1);
    motor_gm6020_init(&m2, 2);
    motor_gm6020_init(&m5, 5);
    motor_set_current(&m1.base, 0.5f);
    motor_set_current(&m2.base, -0.5f);
    motor_set_current(&m5.base, 0.25f);

    tx_capture_t cap = {0};
    motor_t *group0[] = {&m1.base, &m2.base};
    check_int("tx: group0", motor_tx_all(group0, 2, tx_capture, &cap), 0);
    check_int("tx: calls", cap.calls, 1);
    check_int("tx: id", cap.id, 0x1FE);
    check_int("tx: len", cap.len, 8);
    check_int("tx: slot0 high", cap.data[0], 0x20);
    check_int("tx: slot0 low", cap.data[1], 0x00);
    check_int("tx: slot1 high", cap.data[2], 0xE0);
    check_int("tx: slot1 low", cap.data[3], 0x00);

    tx_capture_t cap1 = {0};
    motor_t *group1[] = {&m5.base};
    check_int("tx: group1", motor_tx_all(group1, 1, tx_capture, &cap1), 0);
    check_int("tx: calls1", cap1.calls, 1);
    check_int("tx: id1", cap1.id, 0x2FE);
    check_int("tx: g1 high", cap1.data[0], 0x10);
    check_int("tx: g1 low", cap1.data[1], 0x00);
}

int main(void)
{
    test_set_current();
    test_feedback();
    test_rx_all();
    test_tx();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
