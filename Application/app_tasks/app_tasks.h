#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>
#include "remote.h"
#include "../../Component/MOTOR/Motor/motor.h"

void App_MotorInit(void);
uint8_t App_GetMotorCount(void);

motor_t *App_GetMotor(uint8_t index);
bool Remote_GetData(Remote_t *out);

#endif
