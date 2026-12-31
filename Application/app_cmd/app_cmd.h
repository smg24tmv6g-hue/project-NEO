
#ifndef APP_CMD_H
#define APP_CMD_H

#include "remote.h"
#include "../app_types/app_types.h"

#ifndef APP_RC_SPEED_CH
#define APP_RC_SPEED_CH 3
#endif
//满杆对应的目标转速
#ifndef APP_MAX_RPM
#define APP_MAX_RPM 400.0f
#endif

void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);

#endif
