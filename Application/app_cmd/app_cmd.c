//遥控数据转成统一指令
#include "app_cmd.h"

void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd)
{
    if (cmd==NULL) return;
    cmd->target_rpm=0.0f;
    cmd->target_angle=0.0f;
    cmd->mode=APP_MODE_SPEED;
    cmd->enable=false;
    cmd->alive = false;

    if (rc==NULL) return;
    float speed_norm = Remote_Normalize(rc->ch[APP_RC_SPEED_CH]);
    float angle_norm = Remote_Normalize(rc->ch[APP_RC_ANGLE_CH]);
    cmd->target_rpm = speed_norm * APP_MAX_RPM;
    cmd->target_angle = angle_norm * 90.0f;
    cmd->enable = (rc->sw[1] == APP_RC_ENABLE_SW);
    cmd->alive = rc->online;
    //右拨杆 上2速度 中3位置 其他急停
    cmd->mode = (rc->sw[0]==2) ? APP_MODE_SPEED
              : (rc->sw[0]==3) ? APP_MODE_POSITION
              : APP_MODE_ESTOP;
}
