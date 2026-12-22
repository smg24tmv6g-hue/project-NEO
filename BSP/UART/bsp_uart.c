//
// Created by 23146 on 2026/11/10.
//
#include "bsp_uart.h"
#include <string.h>
#include <stddef.h>
#include "../../Application/main/main.h"
#include "cmsis_os2.h"
#include "stdarg.h"
#include "remote.h"
#define BSP_UART_HANDLE (&huart1)
#define BSP_UART_TIMEOUT 100
#define BSP_UART_RX_SIZE 128
#define BSP_UART_RX_SIZE_MASK (BSP_UART_RX_SIZE - 1)


extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart5;//遥控器信号接收
extern osMessageQueueId_t remote_rxQueueHandle;
static osMutexId_t uart_mutex=NULL;
static uint8_t uart5_buf[REMOTE_FRAME_LEN];


typedef struct {
    uint8_t rx_byte;
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    UART_HandleTypeDef *huart;
    volatile uint8_t rx_buf[BSP_UART_RX_SIZE];
}UART_DATA;
static UART_DATA uart1_data;


void bsp_uart_init(void) {
    uart1_data.rx_head = 0;
    uart1_data.rx_tail = 0;
    uart1_data.huart=BSP_UART_HANDLE;
    HAL_UART_Receive_IT(uart1_data.huart, &(uart1_data.rx_byte), 1);

}

void bsp_uart_rtos_init(void)
{
    uart_mutex = osMutexNew(NULL);
}

int bsp_uart_send(const uint8_t *data, uint16_t length) {
    if (data == NULL || length == 0) {
        return -1;
    }
    if (uart_mutex) {
        osMutexAcquire(uart_mutex, osWaitForever);
    }
    HAL_StatusTypeDef st = HAL_UART_Transmit(BSP_UART_HANDLE, (uint8_t *)data, length, BSP_UART_TIMEOUT);
    if (uart_mutex) {
        osMutexRelease(uart_mutex);
    }
    return (st == HAL_OK) ? 0 :-2;
}

int __io_putchar(int ch) {
    uint8_t c=(uint8_t)ch;
    bsp_uart_send(&c,1);
    return ch;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {//弱定义函数 需要重新定义
    if (huart->Instance == USART1) {//确认串口号
        uint16_t next_head=(uint16_t)((uart1_data.rx_head+1)&BSP_UART_RX_SIZE_MASK);
        if (next_head!=uart1_data.rx_tail) {
            uart1_data.rx_buf[uart1_data.rx_head]=uart1_data.rx_byte;
            uart1_data.rx_head=next_head;
        }
        HAL_UART_Receive_IT(BSP_UART_HANDLE, &uart1_data.rx_byte, 1);
    }
    else if (huart->Instance == UART5) {
        Remote_Msg_t msg;
        memcpy(msg.data,uart5_buf,REMOTE_FRAME_LEN);//内存拷贝 将uart5_buf里的字节拷贝到msg.data里面供remote发送
        (void)osMessageQueuePut(remote_rxQueueHandle,&msg,0,0);
        (void)HAL_UART_Receive_IT(&huart5,uart5_buf,REMOTE_FRAME_LEN);//重新挂起中断接收
    }
}

int bsp_uart_getc(void) {
    if (uart1_data.rx_head==uart1_data.rx_tail) return (-1);
        uint8_t c=uart1_data.rx_buf[uart1_data.rx_tail];
        uart1_data.rx_tail=(uart1_data.rx_tail+1)&BSP_UART_RX_SIZE_MASK;
        return (int)c;

}

uint16_t bsp_uart_available(void) {
    return (uart1_data.rx_head-uart1_data.rx_tail)&BSP_UART_RX_SIZE_MASK;
}

int bsp_uart_read(uint8_t *buf, uint16_t rx_size) {
    if (buf==NULL||rx_size==0) return -1;
    uint16_t n=0;
    while (n<rx_size && uart1_data.rx_tail!= uart1_data.rx_head) {
        buf[n++] = uart1_data.rx_buf[uart1_data.rx_tail];
        uart1_data.rx_tail = (uint16_t)((uart1_data.rx_tail + 1) & BSP_UART_RX_SIZE_MASK);
    }
    return (int)n;
}

int bsp_uart_printf(const char * format, ...) {
    if (format == NULL) return -1;
    char buf[BSP_UART5_BUF];
    va_list ap;//指向可变参数列表
    va_start(ap, format);
    int n =vsnprintf(buf, sizeof(buf), format, ap);//返回值为本应该写入的字符数
    va_end(ap);
    if (n<0) return -1;
    if (n>=(int)sizeof(buf)) n=(int)sizeof(buf)-1;//写入字符数大于缓冲区最大容纳量时限制为最大容量
    return bsp_uart_send((const uint8_t*)buf,(uint16_t) n);
}//代替__io_putchar调用bsp_uart_send,避免字符串被截断

void bsp_uart5_start(void)
{
    (void)HAL_UART_Receive_IT(&huart5,uart5_buf,REMOTE_FRAME_LEN);
}

volatile uint32_t g_uart5_err = 0;//任务打印 中断禁止用printf()否则延长中断时长
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == UART5) {
        g_uart5_err = huart->ErrorCode;//记录错误类型
        huart->ErrorCode = HAL_UART_ERROR_NONE;//清除错误类型
        (void)HAL_UART_Receive_IT(&huart5, uart5_buf, REMOTE_FRAME_LEN);//重新挂中断接收
    }
}