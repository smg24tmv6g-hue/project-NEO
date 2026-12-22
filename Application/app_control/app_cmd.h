//遥控数据转成应用层统一指令 映射只放在这里
#ifndef APP_CMD_H
#define APP_CMD_H

#include "remote.h"
#include "app_control.h"

//通道(实测) 0右横 1右纵 2左横 3左纵
#ifndef APP_RC_SPEED_CH
#define APP_RC_SPEED_CH      3     //速度模式 左摇杆上下
#endif
#ifndef APP_RC_ANGLE_CH
#define APP_RC_ANGLE_CH      3     //位置模式 左摇杆上下(ch2右边只到1172用这轴)
#endif

//左拨杆使能 实测上/中=1 下=0 用1使能
#ifndef APP_RC_ENABLE_SW
#define APP_RC_ENABLE_SW     1
#endif

//满杆对应的目标转速
#ifndef APP_MAX_RPM
#define APP_MAX_RPM          200.0f
#endif

//填遥控指令 rc为空输出全0不使能
void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);

#endif
