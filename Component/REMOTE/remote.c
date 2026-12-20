//
// Created by 23146 on 2026/12/1.
//
#include "remote.h"

bool Remote_Decode(const uint8_t *buf, uint16_t len, Remote_t *out)
{
    if (buf==NULL || out==NULL) return false;
    if (len!=REMOTE_FRAME_LEN) return false;
    uint16_t ch0=(uint16_t)((buf[0]|(buf[1]<<8)) & 0x07FFu);
    uint16_t ch1=(uint16_t)(((buf[1]>>3)|(buf[2]<<5)) & 0x07FFu);
    uint16_t ch2=(uint16_t)(((buf[2]>>6)|(buf[3]<<2)|(buf[4]<<10)) & 0x07FFu);
    uint16_t ch3=(uint16_t)(((buf[4]>>1)|(buf[5]<<7)) & 0x07FFu);//根据一个通道11bit将不同字节的bit组合
    uint16_t ch4=(uint16_t)(buf[16]|((uint16_t)buf[17]<<8));//手册上最特殊的一个通道值 在第16 17字节上
    if (ch0<REMOTE_CH_MIN || ch0>REMOTE_CH_MAX) return false;
    if (ch1<REMOTE_CH_MIN || ch1>REMOTE_CH_MAX) return false;
    if (ch2<REMOTE_CH_MIN || ch2>REMOTE_CH_MAX) return false;
    if (ch3<REMOTE_CH_MIN || ch3>REMOTE_CH_MAX) return false;//避免离线状态下接收到垃圾值
    uint8_t s1=(uint8_t)((buf[5]>>4) & 0x03u);
    uint8_t s2=(uint8_t)((buf[5]>>6) & 0x03u);//根据手册sw摇杆值为2bit 分别表示3种状态
    if (s1==0) return false;
    /* 实测左拨杆下档 = sw[1]=0，是它的正常关闭值；垃圾帧由通道范围检查挡掉 */
    out->ch[0]=(int16_t)ch0;
    out->ch[1]=(int16_t)ch1;
    out->ch[2]=(int16_t)ch2;
    out->ch[3]=(int16_t)ch3;
    out->ch[4]=(int16_t)ch4;
    out->sw[0]=s1;
    out->sw[1]=s2;
    return true;
}

float Remote_Normalize(int16_t ch)
{
    float v=(float)(ch-REMOTE_CH_CENTER);
    if (v>-20.0f && v<20.0f) return 0.0f;//
    v /=660.0f;
    if (v>1.0f) v=1.0f;
    if (v<-1.0f) v=-1.0f;
    return v;
}