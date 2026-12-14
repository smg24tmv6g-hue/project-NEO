//
// 遥控(DBUS) -> 应用层统一指令的适配层
// 只有这里知道"哪个摇杆是油门、哪个拨杆是使能",
// 这样应用层就不依赖 Remote 模块。
//
#ifndef APP_CMD_H
#define APP_CMD_H

#include "remote.h"
#include "app_control.h"

/* 油门摇杆通道: 0=右横 1=右纵 2=左纵 3=左横 */
#ifndef APP_RC_THROTTLE_CH
#define APP_RC_THROTTLE_CH   2
#endif

/* 使能拨杆位置 (1=上 2=中 3=下) */
#ifndef APP_RC_ENABLE_SW
#define APP_RC_ENABLE_SW     3
#endif

/* 满杆对应的目标转速 */
#ifndef APP_MAX_RPM
#define APP_MAX_RPM          200.0f
#endif

/* 用最新遥控快照填充 *cmd; rc 为 NULL(离线)时输出全零且不使能 */
void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);

#endif
