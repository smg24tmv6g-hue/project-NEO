//遥控数据转成统一指令
#include "app_cmd.h"

void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd)
{
    if (cmd==NULL) return;
    cmd->target_rpm=0.0f;
    cmd->mode=APP_MODE_SPEED;
    cmd->enable=false;
    cmd->alive = false;

    if (rc==NULL) return;
    float speed_norm = Remote_Normalize(rc->ch[APP_RC_SPEED_CH]);
    cmd->target_rpm = speed_norm * APP_MAX_RPM;
    cmd->enable = (rc->sw==2 || rc->sw==3);
    cmd->alive =rc->online;
    //右拨杆 上/中速度使能 下停止 非法值急停
    cmd->mode = (rc->sw==0) ? APP_MODE_ESTOP : APP_MODE_SPEED;
}
