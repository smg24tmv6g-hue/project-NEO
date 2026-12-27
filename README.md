# projectneo —— STM32H723 + FreeRTOS 电控框架

RoboMaster 电控二阶段项目。一个**能看懂、能上手、能扩展**的嵌入式控制框架：

- **分层**：Core / BSP / Component / Application，依赖单向；
- **逻辑可测**：协议、算法、状态机全部零 HAL，178 条主机断言在 PC 上跑；
- **异常成体系**：遥控失联、电机反馈丢失、过温、急停统一进 FAULT，默认输出为零；
- **可扩展**：电机对象化、指令源适配层 `app_cmd`，换输入源/加电机不影响应用层。

主控：STM32H723VGT6（Cortex-M7，480 MHz）
RTOS：FreeRTOS（CMSIS-RTOS2 接口，tick 1 kHz，heap 32 KB）
工具链：STM32CubeMX + CMake + arm-none-eabi-gcc + OpenOCD/ST-Link

---

## 1. 快速开始

### 1.1 构建与烧录

```powershell
cmake --build build\Debug
```

产物：`build\Debug\projectneo.elf`。
烧录使用 ST-Link（也可换Dap-Link） + OpenOCD（CLion 配置或命令行）：

```
program build/Debug/projectneo.elf verify reset exit
```

### 1.2 主机单测（不需要板子）

推荐用 CMake/CTest（不依赖具体路径，Linux/macOS 也能跑）：

```powershell
cmake -S TEST -B TEST/build
cmake --build TEST/build
ctest --test-dir TEST/build --output-on-failure
```

Windows 上如果 CMake 没自动找到 MinGW gcc，可以显式指定：
```powershell
cmake -S TEST -B TEST/build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=D:/MSYS2/ucrt64/bin/gcc.exe
```

原有的 `build_test.bat` 仍可用（里面写死了 GCC 路径，换机器需要改 `set GCC=` 那一行）。

> CTest 显示的 `7/7` 是 7 个测试**程序**；每个程序内部还会打印 `==== x/x passed ====`。把 7 个程序加起来，当前是 178 条断言（见 §10.1）。

### 1.3 上电后的安全操作顺序

> 本机实测的拨杆映射（**和常见 DR16 资料不同，务必按这个来**）：

| 物理拨杆 | 位置 | 作用 |
|---|---|---|h
| **左拨杆** | 上 / 中（值 1） | 使能 ON |
| **左拨杆** | 下（值 0） | 使能 OFF |
| **右拨杆** | 上（值 2） | 模式：速度 |
| **右拨杆** | 中（值 3） | 模式：位置 |
| **右拨杆** | 下（值 1） | 模式：急停 |

推荐流程：

1. 上电前把**左拨杆放在下方（关闭）**、右拨杆放在上或中；串口 115200 看遥测，应看到 `state=1`（IDLE，橙色灯）；
2. 把左拨杆拨到上或中 → `state=2`（RUN，前提是电机反馈在线且无其他故障）；这是使能的**上升沿**，上电时如果已经在使能位不会自动启动；
3. 速度模式：左摇杆**上下**控制转速（±200 rpm）；
4. 位置模式：左摇杆**上下**控制角度（相对参考角 ±80°）；
5. 右拨杆拨到下 → `state=3`、`fault=0x8`（急停，红灯闪 + 每秒报警）；
6. 恢复：先把右拨杆回到上/中，再把**左拨杆先回下、再拨上**（重新制造上升沿）。

> 急停/故障后必须“先松再按”，这是有意的锁存设计，不是 bug。

### 1.4 状态灯与蜂鸣器

| 状态 | 灯（WS2812，10 ms 基准） | 蜂鸣器 |
|---|---|---|
| INIT | 黄色闪（255,255,0；100 ms 亮/灭） | — |
| IDLE | 橙色常亮（230,116,0） | — |
| RUN · 速度 | 蓝色常亮（0,160,255） | — |
| RUN · 位置 | 紫色常亮（133,0,255） | — |
| FAULT | 红色闪（255,0,0；50 ms 亮/灭） | 每秒一声（1 kHz / 200 ms） |
| 按键 PA15 | — | 短鸣（2 kHz / 100 ms） |

### 1.5 遥测（USART1，115200 8N1，5 Hz）

```
state=2 target_rpm=0 target_angle=117.4 actual_angle=117.4 rpm=0 target_current=0 motor_online=1 fault=0x0 remote_control=1 mode=0
```

| 字段 | 含义 |
|---|---|
| `state` | 0=INIT，1=IDLE，2=RUN，3=FAULT |
| `mode` | 0=速度，1=位置（ESTOP 会进 FAULT，由 `fault=0x8` 表示） |
| `target_rpm` / `rpm` | 速度环目标 / 实际转速 |
| `target_angle` | 位置模式的**绝对**目标角（参考角 + 偏移）；速度模式默认显示当前角 |
| `actual_angle` | GM6020 反馈角，0~360° |
| `target_current` | 下发给电机的电流码（±16384 对应 ±3 A） |
| `fault` | 位标志：`0x1` 遥控失联、`0x2` 电机反馈丢失、`0x4` 过温、`0x8` 急停 |
| `remote_control` | 遥控帧是否有效（200 ms 超时） |
| `motor_online` | 电机反馈是否新鲜（100 ms 内有 0x205 反馈） |

`mode` 只在 RUN 时更新；IDLE/FAULT 下拨右拨杆不会改变它。

---

## 2. 目录与分层

```
Core/                 CubeMX 生成：入口 main.c、时钟/外设/RTOS/中断（freertos.c、stm32h7xx_it.c 等）
Application/app_tasks/ 任务入口实现（CubeMX 任务入口设为 As external）与初始化接口
Application/app_control/ 状态机/安全策略(app_control)、遥控→统一指令适配(app_cmd)
BSP/                  板级驱动：uart / can / imu / led / buzzer
Component/            纯逻辑组件：REMOTE / GM6020 / PID / ATTITUDE / ENCODE_WS2812（各带 CMakeLists）
TEST/                 主机单测：CMakeLists.txt（CTest）、7 个 test_*.c；旧入口 build_test.bat 仍保留
tools/openocd/        OpenOCD 配置
projectneo.ioc        CubeMX 工程
TEST_LOG.md           调试/测试日志（现象 → 假设 → 证据 → 修复）
```

分层与依赖方向：

```
Application  ──► Component / BSP ──► HAL / CubeMX Core
                                     
Component：不 include HAL、不碰 RTOS、不碰硬件，可在 PC 上单测
BSP      ：只封装外设事务（收发一帧/一次 SPI/一个 PWM），不做协议与策略
```

**规则**：

- Component 不允许 `#include "main.h"` 或任何 HAL 头；
- BSP 只做搬运，不理解 0x205/0x1FE、不决定灯语/报警；
- Application 只做“策略”，不碰 HAL；
- 谁决定策略，谁就该能被单测（所以 `app_control`、`app_cmd` 是纯 C）。

---

## 3. 模块职责与接口速查

| 模块 | 输入 → 输出 | 明确不做 |
|---|---|---|
| `bsp_uart` | USART1 字节流 ↔ 环形缓冲/`bsp_uart_printf()`；UART5 DBUS 18 字节 → `remote_rxQueue` | 不解析 DBUS、不决定打印内容 |
| `bsp_can` | FDCAN 收发；ISR 把 CAN 帧 → `can_rxQueue` | 不懂 0x205/0x1FE 含义 |
| `bsp_imu` | SPI2 事务 → 六轴原始计数 / 物理量（mg、dps） | 不做姿态融合 |
| `bsp_led` | `(r,g,b)` → SPI6 24 字节 WS2812 波形 | 不决定灯语 |
| `bsp_buzzer` | 频率/占空比/时长 → TIM12 PWM；需周期调 `tick` | 不决定何时响 |
| `REMOTE` | 18 字节帧 → `Remote_t`（ch/sw；online/last_update_tick 由上层维护）；合法性校验、归一化 | 不收发、不控制 |
| `GM6020` | CAN 帧 ↔ `GM6020_t`；组帧/解析/限幅/角度换算 | 不发送、不调度 |
| `PID` | target/feedback/dt → 控制量；输出/积分限幅 + 条件积分 | 不碰电机、不碰 CAN |
| `ATTITUDE` | 陀螺 rad/s + 加速度 g + dt → 四元数/欧拉角 | 不读传感器、不打印 |
| `ENCODE_WS2812` | `(g,r,b)` → 24 字节位编码 | 不发送 SPI |
| `app_control` | `app_cmd_t + app_fb_t` → `app_out_t`（state / target / pid_enable / fault） | 不驱动电机、不碰 HAL/BSP |
| `app_cmd` | `Remote_t` → `app_cmd_t`；“哪个摇杆/拨杆”只在这里 | 不做状态决策 |

关键接口：

```c
/* REMOTE */
bool  Remote_Decode(const uint8_t *buf, uint16_t len, Remote_t *out);
float Remote_Normalize(uint16_t ch);         /* 原始值无符号；中心 1024，±660 → ±1，死区 ±20 */

/* GM6020 */
void GM6020_Init(GM6020_t *m, uint8_t id);   /* id 1..7，反馈 ID = 0x204+id */
int  GM6020_ParseFrame(GM6020_t *m, uint32_t can_id, const uint8_t *data, uint8_t len);
int  GM6020_PackFrame(const GM6020_t *const motors[], int count,
                      uint8_t group, uint32_t *can_id, uint8_t data[8]);
void GM6020_SetCurrent(GM6020_t *m, int16_t cur);   /* 限幅 ±16384 */
float GM6020_AngleToDeg(uint16_t angle);            /* 0~8191 → 0~360° */
float GM6020_AngleDiffDeg(float target_deg, float actual_deg); /* 卷绕 ±180° */

/* PID */
void  pid_init(pid_ctrl_t *p, float kp, float ki, float kd,
               float out_min, float out_max, float i_min, float i_max);
float pid_update(pid_ctrl_t *p, float target, float feedback, float dt);
void  pid_reset(pid_ctrl_t *p);

/* app_control */
void APP_Control_Init(app_control_t *ac);
void APP_Control_Step(app_control_t *ac, const app_cmd_t *cmd,
                      const app_fb_t *fb, float dt, app_out_t *out);

/* app_cmd */
void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);

/* BSP */
int  bsp_can_init(void);
int  bsp_can_send(uint32_t id, const uint8_t *data, uint8_t len);
int  bsp_imu_read_raw(int16_t acc[3], int16_t gyro[3]);
int  bsp_imu_read_scaled(float acc_mg[3], float gyro_dps[3]);
int  bsp_uart_printf(const char *format, ...);  /* RTOS 后由互斥量保护 */
void bsp_buzzer_beep(uint16_t frequency_hz, uint8_t duty_percent, uint16_t duration_ms);
void bsp_buzzer_tick(void);                     /* 必须被周期任务调用 */
```

> 约定：`int` 返回 0 成功 / 非 0 失败（或负数错误码）；`bool` 返回 true/false；调用方必须检查。
>
> 接口的单位/范围/返回值/线程安全约定集中写在本节和各模块章节；头文件只保留必要的短注释（协议位、硬件实测值等）。第一次用某个模块，先读 README，再对照头文件。
>
> 数据流分层：`REMOTE` 只暴露**无符号原始值**（ch0..ch3 是 11bit，中心 1024）；`Remote_Normalize()` 统一做“减 1024 → 死区 → /660 → ±1”；`app_cmd` 再把 [-1,1] 换成物理单位（rpm / 角度）。原始值不在解析阶段提前改义，换遥控器/换映射时数据含义不会混乱。
>
> 复用入口：每个 Component 和 `app_control/app_cmd` 都有自己的 `CMakeLists.txt`，导出静态库 target：`projectneo::remote`、`::gm6020`、`::pid`、`::attitude`、`::ws2812`、`::app_control`、`::app_cmd`（C11，PUBLIC include 目录）。外部工程可以 `add_subdirectory` 后直接 `target_link_libraries(my_target PRIVATE projectneo::pid)`（若用 `app_cmd`，先加入 `Component/REMOTE` 和 `Application/app_control`）。主机测试工程本身在 `TEST/CMakeLists.txt`。

---

## 4. 数据流与并发

### ① 控制流：遥控 → 电机

```
DR16 ──DBUS(100000,8E1,板载反相)──► UART5
   │ HAL_UART_RxCpltCallback（bsp_uart.c，全工程唯一）
   ▼ 18 字节 → osMessageQueuePut(..., timeout=0)
remote_rxQueue (8 × 18B)
   ▼ RemoteTask：osMessageQueueGet → Remote_Decode 校验
g_remote 快照（临界区，Remote_GetData 读取）
   ▼
PIDTask(100Hz) ── App_CmdFromRemote → app_cmd_t
   ├─ fb: rpm / angle / motor_online(100ms) / over_temp(>60℃)
   ├─ APP_Control_Step → app_out_t（state/mode/target/pid_enable/fault）
   ├─ 速度模式：pid_speed(target_rpm, rpm)
   └─ 位置模式：pid_position(target_angle, angle) → pid_speed(target_rpm, rpm)
   ▼
CANTxTask(1kHz) ── GM6020_PackFrame(motor1) ──► 0x1FE（电流指令）
```

### ② 反馈流：电机 → 控制

```
GM6020 反馈 0x205（ID=1），1 kHz
   ▼ FDCAN RxFIFO0 中断：排空 FIFO → osMessageQueuePut(can_rxQueue)
can_rxQueue (16 × CAN_RX_t)
   ▼ CANRxTask：GM6020_ParseFrame → motor1.feedback + g_last_rx_tick
   ▼ 100 ms 无新帧 → fb.motor_online = false → FAULT(0x2)
```

> FDCAN ISR 必须排空 RX FIFO，否则 RF0N 不会再置位，中断会“死”。

### ③ 姿态支线

```
BMI088 ─SPI2─► ATTITUDETask(5 ms) 读 bsp_imu_read_scaled() → Mahony
                   └► roll/pitch/yaw（每 200 ms 打印一次）
```

> 原先的 IMUTask 已删除：它只是重复读 SPI2 打原始值，删掉后只有一个任务访问 IMU，也消除无互斥并发读的风险。

### ④ 遥测

```
g_remote / g_app_out / motor1（快照） → TelemetryTask(5Hz，Low)
   → USART1 → bsp_uart_printf("state=... mode=...")
```

### 任务表

| 任务 | 优先级(CMSIS) | 栈 | 周期/触发 | 职责 |
|---|---|---|---|---|
| TelemetryTask | Low (8) | 512 words | 200 ms | 5 Hz 遥测 |
| LED_BUZZERTask | Normal (24) | 256 words | 10 ms | 灯语、按键/故障蜂鸣 |
| PIDTask | AboveNormal (32) | 512 words | 10 ms | 状态机 + 级联 PID + 电流 |
| CANTxTask | AboveNormal (32) | 512 words | 1 ms | 组帧并发送电流指令 |
| CANRxTask | High (40) | 512 words | can_rxQueue | 解析反馈、刷新时间戳 |
| ATTITUDETask | AboveNormal (32) | 512 words | 5 ms | Mahony 姿态解算 |
| RemoteTask | High (40) | 512 words | remote_rxQueue | DBUS 解码 + 快照 |

设计要点：

- 事件/IO 密集任务优先级高（CANRx、Remote）；周期控制任务中等；打印/装饰任务最低；
- 周期任务全部用 `osDelayUntil()` 绝对延时，避免累积漂移；
- 任务里不做 `printf` 阻塞控制环（控制环靠遥测任务输出）。

### 共享数据与保护

| 数据 | 写者 | 读者 | 保护方式 |
|---|---|---|---|
| `g_remote` | RemoteTask | `Remote_GetData()` 调用者 | 临界区整体拷贝 |
| `motor1.feedback` | CANRxTask | PIDTask / TelemetryTask | 单写多读；消费时用最新快照 |
| `motor1.target_current` | PIDTask | CANTxTask | 单写单读 |
| `g_last_rx_tick` | CANRxTask | PIDTask | `volatile` 单值 |
| `g_app_out` | PIDTask | LED_BUZZERTask / TelemetryTask | 临界区整体拷贝 |
| `g_remote` 的 online/last_update_tick | RemoteTask | PID/Telemetry | 临界区 |
| `remote_rxQueue` / `can_rxQueue` | ISR | 任务 | CMSIS 队列（按值拷贝） |
| `flag`（PA15 按键） | EXTI 回调 | LED_BUZZERTask | 临界区读清 |

原则：**事件走队列，状态走快照，临界区只保护“拷贝”**；ISR 只入队，绝不做解析、打印或阻塞。

---

## 5. 状态机与安全策略

状态：`APP_INIT → APP_IDLE → APP_RUN / APP_FAULT`；运行模式：`SPEED / POSITION / ESTOP`

| 当前 | 条件 | 下一状态 | 输出 |
|---|---|---|---|
| INIT | 首拍，无故障 | IDLE | 零输出 |
| INIT | 首拍就存在故障（如急停） | FAULT | 零输出 |
| IDLE | `enable` 上升沿且无故障 | RUN | 开始闭环（按当前模式） |
| IDLE | `enable` 上电时已为高 | IDLE | 不启动（防误启动） |
| RUN | 任一故障：遥控失联/电机丢失/过温/急停 | FAULT | 零输出并锁存 |
| RUN | `enable` 回到 0 | IDLE | 零输出 |
| FAULT | 故障消失 **且** `enable` 再次上升沿 | RUN | 重新闭环 |

- **使能上升沿**：`cmd->enable && !ac->enable_prev`，`enable_prev` 在每拍末尾更新；
- **FAULT 锁存**：故障消失不自动恢复，必须“先松再拨”，防止故障自行恢复后突然启动；
- **输出安全**：先写默认零输出（target=0、`pid_enable=false`），只有 RUN 分支才改写；
- **故障原因**：`fault_reason` 位标志可叠加（`0x1` 遥控失联、`0x2` 电机丢失、`0x4` 过温、`0x8` 急停）；
- **模式只在 RUN 生效**：IDLE/FAULT 时 `mode` 保持上次值；
- **位置参考角**：进入位置模式（`entered || mode_change`）时记 `angle_reference = 当前角度`，该拍目标=参考角；之后 `target_angle = angle_reference + clamp(摇杆偏移, ±80°)`；
- **软限位**：限制的是**相对参考角的偏移 ±80°**，不是绝对角度；
- **角度卷绕**：位置误差用 `GM6020_AngleDiffDeg` 归一化到 ±180°，取最短路径；
- **速度模式**：`target_rpm = 摇杆归一化 × 200 rpm`。

---

## 6. 遥控器映射（实测定制）

### 6.1 通道（本机实测）

| 摇杆轴 | 通道 |
|---|---|
| 右摇杆左右 | ch0 |
| 右摇杆上下 | ch1 |
| 左摇杆左右 | ch2（**右半侧异常，见 6.3**） |
| 左摇杆上下 | ch3 |

### 6.2 拨杆（本机实测）

| 字段 | 物理拨杆 | 各位置值 | 用途 |
|---|---|---|---|
| `sw[0]` | 右拨杆 | 上=2，中=3，下=1 | 模式 |
| `sw[1]` | 左拨杆 | 上/中=1，下=0 | 使能 |

当前 `app_cmd` 映射：

- 使能：`sw[1] == 1`（上/中使能，下关闭）；
- 模式：`sw[0]==2` → 速度；`sw[0]==3` → 位置；其他（1/0）→ 急停；
- 速度与位置通道都在 `app_cmd.h` 的 `APP_RC_SPEED_CH` / `APP_RC_ANGLE_CH` 里（当前都是 ch3）；
- `Remote_Decode` 保留 `sw[0]==0` 判非法、允许 `sw[1]==0`（因为左拨杆下档就是正常关闭值）。垃圾/failsafe 帧仍由通道范围（200~1848）挡掉。

### 6.3 已知硬件异常

- 左摇杆横向轴 ch2 的右半侧最大只有 ~1172（其他轴约 1600，满量程约 1684），因此位置角暂用 ch3；
- 左拨杆上/中输出相同值 1（只有两档有效），所以“使能”实际是上或中；
- 原始通道是 **11 bit 无符号**（0..2047，中心 1024），`Remote_t.ch` 用 `uint16_t` 保存（只存 ch0..ch3）；bytes16-17 的 16 bit 额外字段（一些教程叫 ch4，实验室参考代码叫 reserved）不解析、不保存，不能直接当成拨轮。归一化时先转 `int32_t` 再减 1024，避免无符号下溢；
- 对照实验室参考代码（troBot 的 `dr16.cc`）：正常遥控的 `ch0..ch3` 应在 364..1684、`s1/s2` 应为 1..3（1=上，3=中，2=下）。本机实测的 ch2 右行程和左拨杆下档=0 不符合该标准，说明**这台遥控器个体异常**；本工程为兼容这台遥控器放宽了校验（200..1848、允许 sw[1]=0）并调整了映射；
- 换遥控器或修好 ch2 后，要同步修改 `app_cmd.h`、`remote.c` 的校验/映射和 `TEST/test_app_cmd.c`，并重跑单测。

---

## 7. 控制算法

### 7.1 速度环（PIDTask，100 Hz）

```c
pid_init(&pid_speed, 6.0f, 0.1f, 0.1f, -2000.0f, 2000.0f, -2000.0f, 2000.0f);
```

- 位置式 PID，100 Hz，`dt` 用 `osKernelGetTickCount()` 实测并 clamp 到 [0.001, 0.05] s；
- 输出限幅 ±2000、积分限幅 ±2000，条件积分抗饱和；
- 速度模式：`target_rpm` 来自摇杆（±200 rpm）。

### 7.2 位置环（串级）

```c
pid_init(&pid_position, 3.0f, 0.0f, 0.0f, -100.0f, 100.0f, -20.0f, 20.0f);
```

- 外环输入：`err = AngleDiffDeg(target_angle, actual_angle)`；
- 外环输出：目标 rpm（限幅 ±100 rpm）；
- 内环：速度环 `pid_speed(target_rpm, rpm)` → 电流；
- 外环 `ki=0`，到位会有一点静差；位置环参数/阶跃数据仍待上板整定。

### 7.3 角度

- GM6020 反馈 `angle` 是单圈 0~8191；
- `AngleToDeg = angle × 360 / 8192`；
- 位置目标 = 参考角 + 偏移；计算误差时会自动卷绕到 ±180°；
- 目标角可能超过 360 或为负，PID 内部以最短路径处理。

---

## 8. 设计理念与取舍

### 8.1 这套框架的定位

一个给电控组后续队员使用、能在 PC 上先验证逻辑的 **C11 轻量电控框架**：

- 纯逻辑组件不依赖 HAL/RTOS，可以单独编译、单独测试；
- 每个组件有自己的 CMake target，外部工程可以直接 `add_subdirectory` 复用；
- 输入适配、安全状态机、电机协议分层，增加功能时尽量只动一层；
- 单仓库、C 语言，不追求“大而全”的通用框架。

### 8.2 设计目标（按优先级）

1. **安全优先**：输出默认 0；使能上升沿；故障锁存；急停/失联有明确灯语与停机行为；
2. **逻辑可测**：协议、控制、状态机用主机断言验证（当前 178 条），不等电机、不等板子；
3. **别人能看懂、能上手**：README 从使用者视角写，接口的单位/范围/返回值/线程安全集中在文档里；头文件保持简短注释；
4. **可复用、可扩展**：组件有稳定 API 和自己的 CMake target；新增输入源/模式/组件有约定的入口（见 9.5）；
5. **先框架，后功能**：本阶段优先框架清晰度、测试和文档，不继续堆功能。

### 8.3 关键设计决策

| 决策 | 选择 | 不这样会怎样 |
|---|---|---|
| 分层 | Component 零 HAL、可主机单测 | 算法/协议改一次就要上板验证，迭代慢、易错 |
| ISR 职责 | 只入队，不解析/打印 | 中断延时不可控，易丢帧/死锁 |
| 遥控数据 | 快照 + 临界区（只要最新） | 队列积压 → 控制延迟；无临界区 → 结构体撕裂 |
| CAN 反馈 | 队列（事件流，每帧都要） | 快照会丢帧且无法统计 |
| 电机 | 对象化 `GM6020_t` + 组帧表 | 每加一台电机复制一堆 if-else |
| 输出默认 | 先写零，再按 RUN 改写 | 任何路径漏写都可能带着旧输出运行 |
| 使能 | 上升沿启动 | 上电时拨杆在使能位会直接转动 |
| 故障 | FAULT 锁存 + 手动恢复 | 故障自行消失后突然启动，危险 |
| 位置目标 | 参考角 + 相对 ±80° | 绝对角度限幅在当前位置 152° 时会瞬间跳到 80°（无扰失效） |
| 输入源 | `app_cmd` 适配层 | 换手柄/上位机要改状态机和 PID |
| 拨杆映射 | 按实测值写死并单测 | 常见资料与本机相反，写错时要上板才发现 |
| CubeMX | 遥控队列由 CubeMX 生成，CAN 队列在 `app_init_rtos()` 手动创建 | CubeMX 重新生成会把 Item Size 等重置 |

### 8.4 与实验室框架的取舍

实验室的 [trobot](https://github.com/lym12321/trobot) 是面向更大团队的通用框架。它的组件独立、公共/私有头文件分离、CMake 构建等思路值得借鉴；但本项目规模和现有代码不同，采用更轻的选择：

| 方面 | 实验室框架的常见做法 | 本项目选择 | 原因 |
|---|---|---|---|
| 语言 | C++ + 命名空间/类 | C11 + 前缀/对象 + README 接口说明 | 电控组新生以 C 为主；减少语言和抽象负担，先把边界和测试做好 |
| 组件组织 | `components/<name>` 独立组件，常以 submodule 管理 | 单仓库内每个组件一个 CMake target | 当前项目规模不需要多仓库版本管理；`add_subdirectory` 已能隔离和复用 |
| BSP 边界 | `bsp/include`、`bsp/src`、`bsp/internal` 分层 | `BSP/<外设>/` 内放头文件和实现；公共接口和用法写在 README | 先保证板级驱动“只做搬运”；目录细分可在需要时再做 |
| 构建 | CMake presets + 可选组件 | 固件保持 CubeMX/CLion CMake；主机测试用 `TEST/CMakeLists.txt` | 不破坏现有可烧录工程；测试入口统一、可移植 |

**这里的原则**：借“组件独立、公共接口、CMake 复用、主机测试”，不复制 C++/submodule 等具体形式。框架的“自己的设计”是：**C11 轻量、可主机测试、以输入适配层和 CMake target 作为扩展边界**。

当前实验室的 [RM_Framework_H723](https://github.com/TGURM304/RM_Framework_H723) 还采用 CubeMX 的 `As weak`/`As external` 任务入口：任务函数在 App 层实现，入口层只保留 CubeMX 生成的创建代码。本项目现在也把任务入口改为 `As external`，任务实现放到 `Application/app_tasks/`，暂不照搬它的 C++ 类体系。

### 8.5 当前已知边界

这些是**有意的取舍/暂未做的抽象**，不是假装已经支持：

- BSP 是单板专用：`bsp_uart/can/imu` 直接用 CubeMX 的全局句柄（`huart1`、`hfdcan1` 等），不支持多实例；可复用的是 Component，不是 BSP；
- 电机当前只支持一台 GM6020：`PIDTask`/`CANTxTask` 直接使用 `GM6020_t`；换成别种电机/多执行器需要改这部分接线（未来可加 `motor_ops_t` 之类接口）；
- 固件根 CMake 仍直接编译组件源文件，没改成链接组件 target；`projectneo::*` target 目前由主机测试使用，外部工程也可以使用；
- 遥控映射按本机实测写死（本机遥控器有硬件异常，见 6.3）；换标准遥控器需要同时改 `app_cmd`、校验规则和测试；
- 主机测试只覆盖逻辑，不等同于实机上电/电机验证；实机验证方法见 10.2/10.3；
- 任务入口已设为 CubeMX 的 `As external`，任务体集中在 `Application/app_tasks/app_tasks.c`；尚未拆出独立的 demo/电机接口，也还没引入 `app_sys_task/app_sys_ready` 这样的系统任务同步。

---

## 9. 扩展指南

### 9.1 加一台 GM6020

1. 在 `Application/app_tasks/app_tasks.c` 加 `static GM6020_t motor2;`，初始化调用 `GM6020_Init(&motor2, 2)`；
2. `CANTxTask` 的 `motors[]` 数组加 `&motor2`（`PackFrame` 自动按槽位组包）；
3. `CANRxTask` 对 0x206（id=2）调用 `GM6020_ParseFrame(&motor2, ...)` 并刷新其 `last_rx_tick`；
4. 需要的话把第二台电机加入控制/fb。

### 9.2 换指令源（串口/上位机）

1. 在新文件里写一个适配函数，把输入源翻译成 `app_cmd_t`；
2. PIDTask 里把 `App_CmdFromRemote(...)` 换成新的适配调用；
3. `app_control`、PID、状态机不用改（它们只认 `app_cmd_t`）。
   进一步可定义 `cmd_source_t` 接口做多源可插拔（当前未抽象，属已知限制）。

### 9.3 加一种控制模式

1. `app_mode_t` 增加枚举；
2. `app_cmd` 里增加模式映射；
3. `app_control` 里补对应输出逻辑（注意参考值/无扰）；
4. `PIDTask` 增加该模式的输出分支；
5. `test_app_control.c` / `test_app_cmd.c` 补断言。

### 9.4 加一个 Component

1. 目录 `Component/<name>/`，README 给出公开 API 和单位约定；头文件只保留必要的短注释；
2. 不 include HAL/RTOS，用普通 C 类型；
3. 加一个 `CMakeLists.txt`：`add_library(projectneo_<name> STATIC ...)`、`add_library(projectneo::<name> ALIAS ...)`、`target_include_directories(... PUBLIC ...)`；
4. 在 `TEST/test_<name>.c` 写单测，在 `TEST/CMakeLists.txt` 里 `add_subdirectory` 并 `target_link_libraries(... projectneo::<name>)`；旧 `build_test.bat` 可选择保留。

### 9.5 模块接入契约（新增功能前先看）

> 9.4 是“步骤”，这一节是“约束和验收条件”。新增模块不能破坏已有分层和安全规则。

#### 先判断你要加的是哪一类

| 类型 | 放在哪 | 通常要改 | 原则上不要改 |
|---|---|---|---|
| 纯算法/协议（PID、滤波、编码、电机对象） | `Component/<name>` | 新组件、CMake、TEST | HAL/RTOS、状态机 |
| 新输入源（遥控、上位机） | Component 解析 + `app_cmd` 适配 | `app_cmd` 映射/测试、PIDTask 的输入调用 | `app_control` 状态机、PID 算法 |
| 新控制模式 | Application | `app_mode_t`、`app_cmd`、`app_control`、PIDTask 输出、测试 | BSP、电机协议 |
| 新电机/执行器 | Component + BSP | 新组件、CANTx/CANRx/PIDTask 接线（当前限制，见 8.5） | `app_control` 的大部分策略 |
| 新板级外设 | BSP | BSP 实现/头文件、初始化 | Component、状态机 |

#### Component 契约（必须）

1. **目录和构建**：`Component/<name>/` 下放 `<name>.h`/`<name>.c`；`CMakeLists.txt` 导出 `projectneo_<name>` 及别名 `projectneo::<name>`，`PUBLIC` 导出 include 目录，声明 C11；
2. **边界**：不 include HAL/RTOS/`main.h`，不调用 HAL/FreeRTOS API，不访问全局硬件句柄，不打印；需要时间/周期时由调用方传入（例如 PID 的 `dt`），时间戳由上层维护；
3. **API 约定**：函数/类型有统一前缀；接口的初始化顺序、单位、范围、返回值、是否线程安全写在 README 或必要的头文件短注释里；不隐藏全局可变状态；对象用指针传入；
4. **线程安全**：默认不线程安全；共享实例由 Application 用快照/临界区保护，组件自己不加锁、不创建任务；
5. **测试**：在 `TEST/test_<name>.c` 覆盖正常、边界、非法输入；在 `TEST/CMakeLists.txt` 里加 `add_subdirectory` 和测试 target；如果还维护 `build_test.bat`，也要同步；
6. **不影响别人**：不修改不相关模块；若必须改公共 API，先改测试和文档，并在 TEST_LOG 记录原因。

#### Application 接入规则

- **输入只有一处映射**：摇杆/拨杆/通道的物理映射只放在 `app_cmd`；`app_control` 只认 `app_cmd_t`，不感知具体遥控器；
- **状态只有一个归属**：使能上升沿、FAULT 锁存、模式只在 RUN 更新、位置参考角、输出默认 0 都归 `app_control`；不要在 PIDTask 里另写一套状态/急停逻辑；
- **输出只有一条路径**：PIDTask 计算目标电流，CANTxTask 统一组帧发送；不要让其他任务直接发 0x1FE，也不要在故障路径保留旧电流；
- **BSP 只搬运**：ISR/回调里只做收发和入队，不解析协议、不打印、不阻塞；UART5 错误重启接收、CAN FIFO 排空等恢复逻辑不能丢。

#### 完成定义（DoD）

- [ ] `cmake --build TEST/build` 和 `ctest --test-dir TEST/build --output-on-failure` 通过；如果改了 `build_test.bat`，也跑一遍；
- [ ] `cmake --build build\Debug` 固件构建 0 warning；
- [ ] 新组件有 CMake target，且能单独被外部工程 `add_subdirectory` + link；
- [ ] README（必要时加头文件短注释）有单位/范围/返回值/线程安全说明；
- [ ] 更新 README §3 模块表（如有需要）、§8.5 已知边界、TEST_LOG；
- [ ] 现有安全行为不回归：急停、失联、故障锁存、使能上升沿、输出默认 0 的测试仍通过。

### 9.6 CubeMX 重新生成后的检查清单

- UART5：Stop Bits = 1（手册写 8E2，实测必须是 1）、NVIC 已使能；
- FDCAN1：Prescaler/TimeSeg、RxFifo0 元素数、引脚 PD0/PD1；
- 队列：`remote_rxQueue` 的 Item Size=18、depth=8；`can_rxQueue` 在 USER CODE 手动创建（16 × sizeof(CAN_RX_t)）；
- `bsp_uart5_start()` 在队列创建之后调用；
- 任务表/栈大小（Telemetry 512、CANRx 512 words 等）；
- `LED_BUZZERTask` 名字和入口函数；
- 生成后跑一遍 `build_test.bat`。

---

## 10. 测试与验证

### 10.1 主机单测：7 套，178 条

| 测试 | 文件 | 断言数 |
|---|---|---|
| PID | `TEST/test_pid.c` | 14 |
| 姿态 | `TEST/test_attitude.c` | 11 |
| GM6020 | `TEST/test_gm6020.c` | 34 |
| 遥控（DBUS） | `TEST/test_remote.c` | 22 |
| WS2812 编码 | `TEST/test_ws2812.c` | 9 |
| 遥控→指令适配 | `TEST/test_app_cmd.c` | 32 |
| 状态机 | `TEST/test_app_control.c` | 56 |
| **合计** | | **178** |

```bat
build_test.bat
```

测试覆盖了：解码/校验、拨杆映射、通道选择、死区/满幅、角度换算与卷绕、PID 抗饱和、状态机（使能上升沿、故障锁存、急停、参考角无扰、±80° 相对限幅、上电急停等）。

### 10.2 已上板验证

| 项目 | 结果 |
|---|---|
| DBUS 接收/校验 | 通过（UART5 100000 **8E1**，实测） |
| 拨杆映射 | 通过（上表为实测值） |
| CAN/GM6020 反馈 | 通过（接对 CANH/CANL 后 1 kHz 反馈，`fault=0x0`） |
| 速度模式 | 通过（左摇杆上下 → rpm 跟随） |
| 位置模式 | 可无扰进入、角度可控制（当前用 ch3）；阶跃/超调数据待测 |
| 状态机（RUN/IDLE/FAULT） | 通过（主机 56 条 + 上板观察） |
| LED/蜂鸣器 | 通过（按键短鸣、FAULT 每秒报警） |
| IMU 姿态 | 静态水平 roll/pitch < 1°；yaw 无磁力计会漂 |
| 主机单测 | 178/178 |

### 10.3 位置环阶跃测试步骤（下次有电机时做）

目标：给外环参数（`kp_pos` / `ki_pos`）提供实测依据，而不是只看“手感”。

1. **提高采样率**：当前遥测 5 Hz 对阶跃来说太粗。临时把 `TelemetryTask` 周期 200 ms 改成 50 ms（20 Hz），并把 `tick` 对齐也改成 50 的倍数；测完改回。串口 115200 能承载 20 Hz 的遥测行。
2. **进入位置模式**：右拨杆中、左拨杆上/中，`state=2 mode=1`；左摇杆先回中，等 `actual_angle` 稳定。
3. **做阶跃**：快速把左摇杆推到固定偏移（先小后大，如 +20° → +50° → +80°），保持 2 s；再回中 1 s；再做反向。每个台阶至少 20 个采样点。
4. **保存日志**：串口助手/上位机保存原始文本（只取以 `state=` 开头的行）；没有时间戳时按“采样序号 × 50 ms”换算。
5. **算指标**（可直接从日志手算或放 Excel）：
   - 稳态误差 = 最终 `target_angle - actual_angle`
   - 上升时间：`actual_angle` 从 10% 到 90% 阶跃幅度的时间
   - 超调：最大值相对目标的百分比
   - 调节时间：进入 ±2°（或 ±5% 阶梯）误差带并保持的时间
   - 是否振荡：`target_current` / `rpm` 是否来回变号
   - 电流是否饱和：`target_current` 是否长时间顶在 ±2000
6. **参数对比**：基线 `kp_pos=3, ki_pos=0`；试 `kp_pos=6`；如有静差再加 `ki_pos=0.2~0.5`。每组记一条 TEST_LOG，别把没测的参数写进结论。
7. **速度环**：速度模式（右拨杆上，确认 `mode=0`）做目标 ±50、±100 rpm，每个台阶保持 2 s；记录 `target_rpm` / `rpm` / `target_current`，算稳态误差、上升时间、超调、调节时间；有振荡先减小 kp/kd，有静差再考虑 ki。当前基线 `kp_speed=6, ki_speed=0.1, kd_speed=0.1`，每次只改一个参数并记一条 TEST_LOG。

> 安全：电机空转固定好，先 ±20°；异常时左拨杆回下或右拨杆拨到下（急停）。

### 10.4 待验证/已知限制

- **ch2 硬件异常**：左摇杆右半行程只有 1172，位置角暂用 ch3；换遥控器/修复后同步改映射与测试；
- **位置环整定**：`kp_pos=3, ki=0` 尚未做阶跃/超调/静差测试；
- **速度环新参数**（kp=6, ki=0.1, kd=0.1）只做了基本手感验证，阶跃曲线待测；
- **无看门狗/参数保存**：未接 IWDG，未做掉电保存；
- **单电机/单指令源**：CAN 多电机结构支持但主循环只挂 motor1；`app_cmd` 只有遥控；
- **CubeMX 参数易被重置**：每次 Generate 后按 9.6 检查；
- **ch2/左拨杆的“非标准”行为**属于这台遥控器个体，换设备需重新实测（用临时串口打印 b5/ch，然后删掉）。

### 10.5 考核要求对照

| 考核要求 | 实现位置 | 当前状态 |
|---|---|---|
| 遥控摇杆控制目标转速，PID + 电机驱动闭环 | `app_cmd`（ch3→target_rpm）→ `app_control`（速度模式→out.target_rpm）→ PIDTask 速度环 → `GM6020_SetCurrent` → CANTxTask 发 0x1FE | 代码路径完整；**实机目标转速闭环待电机验证** |
| 拨杆切换使能，未使能时摇杆误操作不启动 | 左拨杆 sw[1]=1 使能；`app_control` 上升沿启动；非 RUN 时 `pid_enable=false`、PIDTask 给 0 | 主机测试覆盖；实机拨杆/LED 已验证过 |
| 遥控断联/电机反馈超时停止原运动指令并安全处理 | RemoteTask 200 ms 超时；电机反馈 100 ms 超时 → FAULT；PIDTask 非 RUN 给 0 电流；CANTxTask 持续发 0 | 逻辑和主机测试有；完整实机复测待电机 |
| LED 指示初始化/正常运行/失联或故障 | `LED_BUZZERTask`：INIT 黄闪、IDLE 橙、RUN 速度青/位置紫、FAULT 红闪 | 已上板观察过 |
| 串口观察目标转速/实际转速/控制输出/在线情况 | TelemetryTask：`target_rpm`、`rpm`、`target_current`、`motor_online`、`remote_control`、`fault`、`mode` | 已补齐 `motor_online`；5 Hz |

---

## 11. 调试与记录

- 详细测试/排障记录见 [`TEST_LOG.md`](TEST_LOG.md)：每一节按“现象 → 假设 → 证据 → 修复 → 教训”记录；
- 已撤销的临时打印（`b5/sw0/sw1/ch0..3`、CAN ISR 计数等）均不留在最终代码；需要时重新加、定位后删；
- 仓库里的文档：本 README（使用入口）+ `TEST_LOG.md`（过程记录）。

---

## 12. 代码约定

- 组件返回 0 成功/非 0 失败；调用方检查；
- 共享结构体的“谁写谁读/单位/范围”写在 README 接口表；头文件只留必要短注释；
- 注释只写“不看会误解”的内容：协议位、硬件异常、返回值/单位、非直观原因；大段设计和用法放 README，避免代码里堆长注释；
- ISR 不 `printf`、不延时、不阻塞；
- 周期任务用 `osDelayUntil()`；
- 使用 `taskENTER_CRITICAL()/taskEXIT_CRITICAL()` 配对，不能用 `taskDISABLE_INTERRUPTS()` 配 `taskEXIT_CRITICAL()`（工程里 `configASSERT` 会关中断死循环）；
- 每次 CubeMX Generate 后核对 `.ioc` 与生成代码。
