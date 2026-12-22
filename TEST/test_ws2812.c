//WS2812编码测试 0->0xC0 1->0xF0
#include <stdio.h>
#include "ws2812_encode.h"

static int g_total = 0, g_fail = 0;

static void check_byte(const char *name, uint8_t got, uint8_t want)
{
    g_total++;
    if (got != want) { printf("[FAIL] %-36s got=0x%02X want=0x%02X\n", name, got, want); g_fail++; }
    else             { printf("[ OK ] %-36s got=0x%02X\n", name, got); }
}

static void check_range(const char *name, const uint8_t *out, int start, int end, uint8_t want)
{
    for (int i = start; i < end; i++) {
        if (out[i] != want) {
            printf("[FAIL] %-36s out[%d]=0x%02X want=0x%02X\n", name, i, out[i], want);
            g_fail++; g_total++;
            return;
        }
    }
    g_total++;
    printf("[ OK ] %-36s all=0x%02X\n", name, want);
}

static void test_red(void)
{
    uint8_t out[24];
    ws2812_encode(0, 255, 0, out);
    check_range("red: G bytes", out, 0, 8, 0xC0);
    check_range("red: R bytes", out, 8, 16, 0xF0);
    check_range("red: B bytes", out, 16, 24, 0xC0);
}

static void test_high_bit(void)
{
    uint8_t out[24];
    ws2812_encode(0x80, 0, 0, out);
    check_byte("g=0x80: byte0", out[0], 0xF0);
    check_byte("g=0x80: byte1", out[1], 0xC0);
    check_range("g=0x80: G rest", out, 2, 8, 0xC0);
}

static void test_low_bit(void)
{
    uint8_t out[24];
    ws2812_encode(0, 0, 0x01, out);
    check_range("b=0x01: B before", out, 16, 23, 0xC0);
    check_byte("b=0x01: B last", out[23], 0xF0);
}

static void test_zero(void)
{
    uint8_t out[24];
    ws2812_encode(0, 0, 0, out);
    check_range("zero: 24 bytes", out, 0, 24, 0xC0);
}

int main(void)
{
    test_red();
    test_high_bit();
    test_low_bit();
    test_zero();

    printf("\n==== %d/%d passed ====\n", g_total - g_fail, g_total);
    return (g_fail == 0) ? 0 : 1;
}
