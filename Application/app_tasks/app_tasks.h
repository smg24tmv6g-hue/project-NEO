#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>
#include "remote.h"

void app_init_hw(void);
void app_init_rtos(void);

bool Remote_GetData(Remote_t *out);

#endif
