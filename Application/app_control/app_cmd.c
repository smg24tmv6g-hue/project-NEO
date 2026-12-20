//
// 遥控(DBUS) -> app_cmd_t 适配
//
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
    /* 模式拨杆: 右拨杆 = sw[0]; 实测 上=2 中=3 下=1 */
    cmd->mode = (rc->sw[0]==2) ? APP_MODE_SPEED
              : (rc->sw[0]==3) ? APP_MODE_POSITION
              : APP_MODE_ESTOP;
}
