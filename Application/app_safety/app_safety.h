//
// 安全状态机：只判断现在是否允许输出，不关心速度/位置控制。
//

#ifndef APP_SAFETY_H
#define APP_SAFETY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    APP_INIT =0,//初始化态
    APP_IDLE,//就绪态
    APP_RUN,// 运行态
    APP_FAULT,// 故障锁存态 需要重新使能
} app_state_t;

#define APP_FAULT_CMD_LOST (1u << 0)
#define APP_FAULT_MOTOR_LOST (1u << 1)
#define APP_FAULT_OVER_TEMP (1u << 2)
#define APP_FAULT_ESTOP (1u << 3)

typedef struct {
    bool enable_req;//使能请求
    bool estop;//急停请求
    bool cmd_online;//指令源在线
    bool motor_online;//电机反馈在线
    bool over_temp;//过温
} app_safety_in_t;

typedef struct {
    app_state_t state;
    bool output_enable;//只有 RUN 状态才允许输出
    uint32_t fault_reason;
} app_safety_out_t;

typedef struct {
    app_state_t state;
    bool enable_prev;
    float state_time;
} app_safety_t;

void APP_Safety_Init(app_safety_t *s);
void APP_Safety_Step(app_safety_t *s,const app_safety_in_t *in,float dt,app_safety_out_t *out);

#endif // APP_SAFETY_H
