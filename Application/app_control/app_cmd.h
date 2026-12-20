//
// 遥控(DBUS) -> 应用层统一指令的适配层
// 只有这里知道"哪个摇杆是油门、哪个拨杆是使能",
// 这样应用层就不依赖 Remote 模块。
//
#ifndef APP_CMD_H
#define APP_CMD_H

#include "remote.h"
#include "app_control.h"

// 摇杆通道(实测): 0=右横 1=右纵 2=左横 3=左纵
#ifndef APP_RC_SPEED_CH
#define APP_RC_SPEED_CH      3     /* 速度模式: 左摇杆上下 */
#endif
#ifndef APP_RC_ANGLE_CH
#define APP_RC_ANGLE_CH      3     /* 位置模式: 左摇杆上下（ch2 右半行程只有 1172，改用健康轴） */
#endif

// 使能拨杆: 左拨杆 = sw[1]; 实测 上/中=1, 下=0; 用 1 使能，0 视为关闭
#ifndef APP_RC_ENABLE_SW
#define APP_RC_ENABLE_SW     1
#endif

//满杆对应的目标转速
#ifndef APP_MAX_RPM
#define APP_MAX_RPM          200.0f
#endif

//用最新遥控快照填充 *cmd; rc 为 NULL(离线)时输出全零且不使能
void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);

#endif
