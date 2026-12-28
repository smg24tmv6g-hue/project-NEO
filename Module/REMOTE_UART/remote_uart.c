//
// Created by 23146 on 2026/12/28.
//

#include "remote_uart.h"
#include "remote.h"
#include "bsp_uart.h"
#include <string.h>

static uint8_t remote_buf[REMOTE_FRAME_LEN];
static osMessageQueueId_t rx_queue=NULL;

static void on_frame(const uint8_t *data,uint16_t len,void *ctx) {
    (void)ctx;
    if (rx_queue==NULL || len!=REMOTE_FRAME_LEN) return;

    Remote_Msg_t msg;
    memcpy(msg.data,data,REMOTE_FRAME_LEN);
    (void)osMessageQueuePut(rx_queue,&msg,0,0);
}

void Remote_UartStart(osMessageQueueId_t queue) {
    rx_queue=queue;
    (void)bsp_uart5_start_rx(remote_buf,REMOTE_FRAME_LEN,on_frame,NULL);
}


