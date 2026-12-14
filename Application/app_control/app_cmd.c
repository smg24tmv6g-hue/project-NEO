//
// 遥控(DBUS) -> app_cmd_t 适配
//
#include "app_cmd.h"

void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd)
{
    if (cmd==NULL) return;

    cmd->target_rpm=0.0f;
    cmd->enable=false;
    cmd->alive = false;

    if (rc==NULL) return;
    float norm = Remote_Normalize(rc->ch[APP_RC_THROTTLE_CH]);
    cmd->target_rpm = norm * APP_MAX_RPM;

    cmd->enable = (rc->sw[0] == APP_RC_ENABLE_SW);

    cmd->alive = rc->online;
}
