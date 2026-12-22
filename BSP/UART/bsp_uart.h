//
// Created by 23146 on 2026/11/10.
//

#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>
#include <stdio.h>

#define BSP_UART5_BUF 256//printf缓冲大小

void bsp_uart_init(void);
int  bsp_uart_send(const uint8_t *data, uint16_t length);
void bsp_uart_rtos_init(void) ;
int  bsp_uart_read(uint8_t *buf, uint16_t rx_size);
uint16_t bsp_uart_available(void);
int  bsp_uart_getc(void);
int  bsp_uart_printf(const char * format, ...);//替代__io_putchar
int __io_putchar(int ch);
void bsp_uart5_start(void);//启动遥控器的接收 在remote_rx队列创建之后调用
extern volatile uint32_t g_uart5_err;//UART5错误码 任务里打印
#endif // BSP_UART_H
