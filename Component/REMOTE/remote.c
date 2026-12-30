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
    uint16_t ch3=(uint16_t)(((buf[4]>>1)|(buf[5]<<7)) & 0x07FFu);
    uint8_t s1=(uint8_t)((buf[5]>>4) & 0x03u);
    uint8_t s2=(uint8_t)((buf[5]>>6) & 0x03u);

    if (ch0<REMOTE_CH_MIN || ch0>REMOTE_CH_MAX) return false;
    if (ch1<REMOTE_CH_MIN || ch1>REMOTE_CH_MAX) return false;
    if (ch2<REMOTE_CH_MIN || ch2>REMOTE_CH_MAX) return false;
    if (ch3<REMOTE_CH_MIN || ch3>REMOTE_CH_MAX) return false;
    if (s1==0) return false;
    //s2=0 先放行，匹配本机遥控实测

    out->ch[0]=ch0;
    out->ch[1]=ch1;
    out->ch[2]=ch2;
    out->ch[3]=ch3;
    out->sw[0]=s1;
    out->sw[1]=s2;
    return true;
}

float Remote_Normalize(uint16_t ch)
{
    float valid=(float)((int32_t)ch - (int32_t)REMOTE_CH_CENTER);
    if (valid>-20.0f && valid<20.0f) return 0.0f;
    valid /=660.0f;
    if (valid>1.0f) valid=1.0f;
    if (valid<-1.0f) valid=-1.0f;
    return valid;
}