//
// Created by 23146 on 2026/12/29.
//

#include "register_gm6020.h"
//
// Created by 23146 on 2026/11/26.
//


void GM6020_Init(GM6020_t *m,uint8_t id) {
    if (m==0) return;
    m->id=(id>=1&&id<=7)?id:1;//id不对先回1
    m->target_current=0;
    m->feedback.current=0;
    m->feedback.speed=0;
    m->feedback.temperature=0;
    m->feedback.angle=0;
    m->last_rx_tick=0;
    m->online=0;
}

int GM6020_ParseFrame(GM6020_t *m,uint32_t can_id,const uint8_t *data,uint8_t len) {
    if (m==0||data==0||len<8) return 0;//先比对id 数据长度为经典CAN数据长度最多8字节
    if (can_id!=(uint32_t)(0x204u+(m->id)))return 0;//手册给出canid=ID+0x204
    m->feedback.angle=(uint16_t)(((uint16_t)data[0]<<8)|data[1])&0x1FFFu;//手册上DATA[0]在高8位
    m->feedback.speed=(int16_t)(((uint16_t)data[2]<<8)|data[3]);
    m->feedback.current=(int16_t)(((uint16_t)data[4]<<8)|data[5]);
    m->feedback.temperature=data[6];//均为手册数据查询
    return 1;
}

void GM6020_SetCurrent(GM6020_t *m, int16_t cur)
{
    if (m==0) return;
    if (cur>16384) cur=16384;//手册上-+16384对应着-+3A
    if (cur<-16384) cur=-16384;
    m->target_current = cur;
}

int GM6020_PackFrame(const GM6020_t *const motors[], int count,
                     uint8_t group, uint32_t *can_id, uint8_t data[8])
{
    if (motors == 0 || can_id == 0 || data == 0 || count <= 0) return 0;
    uint8_t id_low=(group==0)?1:5;//组内第一个ID
    uint8_t id_high=(group==0)?4:7;//组内最后一个ID group0为1~4 group1为5~7还有手册给的NULl位
    *can_id=(group==0)?0x1FEu:0x2FEu;//确定canid使用的控制帧报文标识符1~4为0x1FEu 5~7为0x2FEu
    for (int i=0; i<8; i++) data[i] = 0;//空槽清零
    int filled=0;
    for (int i=0;i<count;i++) {
        const GM6020_t *m=motors[i];
        if (m==0) continue;
        if (m->id<id_low || m->id>id_high) continue; //不属于这组则跳过
        int slot = (int)m->id-(int)id_low;//0到3
        //目前只能做到在一帧里控制电机转动电流
        int16_t c= m->target_current;
        data[slot*2+0]=(uint8_t)((uint16_t)c>>8);//高字节
        data[slot*2+1]=(uint8_t)((uint16_t)c & 0xFFu);//低字节
        filled++;
    }
    return (filled>0)?1:0;
}

float GM6020_AngleDiffDeg(float target_deg,float actual_deg) {
    float err = target_deg - actual_deg;
    if (err >  180.0f) err -= 360.0f;
    if (err < -180.0f) err += 360.0f;
    return err;
}

float GM6020_AngleToDeg(uint16_t angle) {
    float deg=(angle*360.0f/8192.0f);
    return deg;
}