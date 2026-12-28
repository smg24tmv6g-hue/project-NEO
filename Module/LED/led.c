//
// LED
//

#include "led.h"
#include "bsp_spi.h"
#include "bsp_time.h"
#include "ws2812_encode.h"

void led_set(uint8_t r,uint8_t g,uint8_t b) {
    uint8_t spi_buf[24];
    ws2812_encode(g,r,b,spi_buf);
    (void)bsp_spi_transmit(BSP_SPI_6,spi_buf,24);
    bsp_delay_ms(2);
}

void led_boot(void) {
    for (int i=0;i<2;i++) {
        led_set(0,255,0);
        bsp_delay_ms(100);
        led_set(0,0,0);
        bsp_delay_ms(100);
    }
}
