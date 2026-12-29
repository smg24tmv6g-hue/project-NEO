#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>
#include "remote.h"
#include "../../Component/MOTOR/Motor/motor.h"

void app_init_hw(void);
void app_init_rtos(void);

motor_t *App_GetMotor(void);
bool Remote_GetData(Remote_t *out);

#endif
