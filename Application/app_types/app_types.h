//
// 应用层公共类型
//

#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdbool.h>

typedef enum {
    APP_MODE_SPEED=0,//速度模式
    APP_MODE_POSITION=1,//位置模式
    APP_MODE_ESTOP=2,//停止
}app_mode_t;

typedef struct {
    float target_rpm;//目标转速rpm
    bool enable;//使能请求
    bool alive;//指令源在线
    float target_angle;//位置模式下的目标偏移
    app_mode_t mode;
}app_cmd_t;

typedef struct {
    float rpm;//实际转速rpm
    bool motor_online;//电机反馈是否新鲜
    bool over_temp;//是否过温
    float angle_deg;//实际角度
}app_fb_t;

#endif //APP_TYPES_H
