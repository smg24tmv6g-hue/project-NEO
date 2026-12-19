# projectneo —— STM32H723 电控框架

RoboMaster 电控二阶段考核项目。目标不是"把功能堆出来"，而是做一个**别人能看懂、能上手、能扩展**的嵌入式控制框架：

- **分层清晰**：Core / BSP / Component / Application，依赖单向；
- **逻辑可测**：算法和协议组件零 HAL 依赖，130 条主机断言在 PC 上跑；
- **异常成体系**：失联、反馈丢失、过温统一进 FAULT，默认输出为零（fail-safe）；
- **可扩展**：电机对象化、指令源适配层（`app_cmd`），换硬件/换输入源不改应用层。

主控：STM32H723VGT6（Cortex-M7，480 MHz）
RTOS：FreeRTOS（CMSIS-RTOS2 接口，tick 1 kHz，heap 32 KB）
工具链：STM32CubeMX 生成 + CLion/CMake 构建 + arm-none-eabi-gcc

---

## 1. 功能概览

| 功能 | 说明 |
|---|---|
| DBUS 遥控接收 | DR16 → UART5（100000 8E1，板载反相器），18 字节帧 → 队列 → 解包 → 合法性校验 |
| 遥控控制 | s1 拨杆使能（上升沿）；s2 模式：速度 / 位置 / 急停；速度=左摇杆上下(ch3)、位置=左摇杆左右(ch2) |
| 速度闭环 | 位置式 PID（100 Hz，实测 dt，输出/积分限幅 + 条件积分抗饱和） |
| 位置闭环 | 串级：位置外环（角度误差 → 目标 rpm，±180° 卷绕、±100 rpm 限幅）→ 速度内环 → 电流；软限位 ±80°、无扰切换 |
| GM6020 驱动 | 电流模式，控制帧 `0x1FE`，反馈帧 `0x205`，对象化 + 多电机组帧 |
| 失联保护 | 遥控 200 ms 无有效帧、电机反馈 100 ms 无帧、过温、急停 → 零电流 + 撤使能 |
| 姿态解算 | BMI088（SPI2）→ Mahony（200 Hz）→ roll/pitch/yaw |
| 状态指示 | WS2812（SPI6 编码）按 `app_out.state` 映射：IDLE 琥珀慢闪 / RUN 速度 青 / RUN 位置 蓝 / FAULT 红快闪 |
| 遥测 | 独立低优先级任务 5 Hz 输出 state/mode/target_rpm/target_angle/actual_angle/rpm/current/fault/rc |

---

## 2. 硬件与引脚

| 外设 | 引脚 | 说明 |
|---|---|---|
| USART1 | PA9 TX / PA10 RX | 调试口，115200 8N1；`bsp_uart_printf` 输出 |
| UART5 | PD2 RX（PC12 TX 未用） | 遥控器 DBUS，100000 8E1，接板载 SBUS 反相口 |
| FDCAN1 | PD0 RX / PD1 TX | Classic CAN，1 Mbps；接电机 |
| SPI2 | PB13 SCK / PC1 MOSI / PC2_MISO_C | BMI088；片选 PC0（加速度计）、PC3（陀螺） |
| SPI6 | PA5 SCK / PA7 MOSI | WS2812 数据编码输出 |
| TIM12 CH2 | PB15 | 无源蜂鸣器 PWM |

---

## 3. 软件架构

```
┌──────────────────────────────────────────────────────────┐
│ Application                                               │
│   app_control : 状态机 + 使能/故障策略                     │
│   app_cmd     : 遥控(DBUS) → 统一指令 app_cmd_t 的适配层   │
├──────────────────────────────────────────────────────────┤
│ Component（纯逻辑，零 HAL，可主机单测）                     │
│   REMOTE   DBUS 解包/校验/归一化                           │
│   GM6020   电机对象：解析/组帧/限幅                        │
│   PID      位置式 PID + 抗饱和                             │
│   ATTITUDE Mahony 姿态                                     │
│   ENCODE_WS2812 灯珠位编码                                 │
├──────────────────────────────────────────────────────────┤
│ BSP（板级驱动，碰 HAL）                                     │
│   bsp_uart  USART1 收发/环形缓冲 + UART5 帧入队 + 统一回调  │
│   bsp_can   FDCAN 启动/发送 + ISR 入队                     │
│   bsp_imu   SPI2 读写 BMI088                               │
│   bsp_led   SPI6 发码                                      │
│   bsp_buzzer TIM12 PWM                                     │
├──────────────────────────────────────────────────────────┤
│ Core（CubeMX 生成：时钟/外设/RTOS/中断）                    │
└──────────────────────────────────────────────────────────┘
```

**依赖规则**：Application → Component / BSP → HAL。
Component 不允许 `#include "main.h"` 或任何 HAL 头文件——这是"可主机单测"的前提。

### 目录结构

```
Core/                 CubeMX 生成：main.c（任务体）、外设初始化、中断
BSP/                  板级驱动（uart/can/imu/led/buzzer）
Component/            纯逻辑组件（REMOTE/GM6020/PID/ATTITUDE/ENCODE_WS2812）
Application/          app_control（状态机）、app_cmd（指令源适配）
TEST/                 主机单测（C 语言 assert 风格）+ test_ws2812.c
docs/                 设计/复习文档
TEST_LOG.md           逐章调试记录（现象、假设、证据、结论）
build_test.bat        一键编译并运行 5 套主机测试
projectneo.ioc        CubeMX 配置
```

---

## 4. 模块职责

| 模块 | 职责（输入 → 输出） | 明确不做 |
|---|---|---|
| `bsp_uart` | 字节流 → USART1 环形缓冲 / UART5 18 字节入队；`bsp_uart_send()` | 不解析协议、不决定打印内容 |
| `bsp_can` | CAN 帧 → `can_rxQueue`；`bsp_can_send()` | 不懂 0x205/0x1FE 语义 |
| `bsp_imu` | SPI2 事务 → 六轴原始值 / 物理量 | 不做姿态融合 |
| `bsp_led` | `(r,g,b)` → SPI6 24 字节 + latch | 不决定灯语 |
| `bsp_buzzer` | 频率/开关 → TIM12 CCR | 不决定何时响 |
| `REMOTE` | 18 字节 → `Remote_t`（ch/sw/online），含合法性校验与 `Remote_Normalize` | 不收发、不控制 |
| `GM6020` | CAN 帧 ↔ `GM6020_t`；`PackFrame` 8 字节 | 不发送、不调度 |
| `PID` | target/feedback/dt → 一个控制量 | 不碰电机、不碰 CAN |
| `ATTITUDE` | 陀螺 rad/s + 加速度 g + dt → 四元数/欧拉角 | 不读传感器、不打印 |
| `app_control` | `app_cmd_t + app_fb_t` → `app_out_t`（state/target/pid_enable/fault） | 不驱动电机、不碰 HAL/BSP |
| `app_cmd` | `Remote_t` → `app_cmd_t`；"哪个摇杆/拨杆"只在这里 | 不做状态决策 |

关键接口：

```c
/* REMOTE */
bool Remote_Decode(const uint8_t *buf, uint16_t len, Remote_t *out);
float Remote_Normalize(int16_t ch);

/* GM6020 */
int  GM6020_ParseFrame(GM6020_t *m, uint32_t can_id, const uint8_t *data, uint8_t len);
int  GM6020_PackFrame(const GM6020_t *const motors[], int count,
                      uint8_t group, uint32_t *can_id, uint8_t data[8]);
void GM6020_SetCurrent(GM6020_t *m, int16_t cur);

/* PID */
void  pid_init(pid_ctrl_t *p, float kp, float ki, float kd,
               float out_min, float out_max, float i_min, float i_max);
float pid_update(pid_ctrl_t *p, float target, float feedback, float dt);

/* app_control */
void APP_Control_Init(app_control_t *ac);
void APP_Control_Step(app_control_t *ac, const app_cmd_t *cmd,
                      const app_fb_t *fb, float dt, app_out_t *out);

/* app_cmd */
void App_CmdFromRemote(const Remote_t *rc, app_cmd_t *cmd);
```

---

## 5. 数据流与并发

### ① 控制流：遥控 → 电机

```
DR16 ──DBUS(100k,8E1,反相)──► UART5
   │ 中断 HAL_UART_RxCpltCallback（全工程唯一，位于 bsp_uart.c）
   ▼ 18 字节 → osMessageQueuePut(timeout=0)
remote_rxQueue (8 × 18B)
   ▼ osMessageQueueGet → Remote_Decode 合法性校验
RemoteTask ──► g_remote 快照（taskENTER_CRITICAL 保护）
   ▼ Remote_GetData(&rc)
PIDTask(100Hz) ── app_cmd → cmd
   ├── fb: rpm / motor_online(100ms) / over_temp(>60℃)
   ├── APP_Control_Step → out
   ├── out.pid_enable ? pid_update → GM6020_SetCurrent : 0
   ▼ target_current
CANTxTask(1kHz) ── GM6020_PackFrame ──► 0x1FE ──► 电机
```

### ② 反馈流：电机 → 控制

```
电机 1kHz 0x205
   ▼ FDCAN ISR：无条件排空 RX FIFO（否则 RF0N 不再置位 → 中断死锁）
can_rxQueue (16 × CAN_RX_t)
   ▼ CANRxTask
GM6020_ParseFrame → motor1.feedback + last_rx_tick + g_last_rx_tick
   ▼
PIDTask 读 feedback.speed；g_last_rx_tick 超 100ms → 零电流 + pid_reset
```

### ③ 姿态支线

```
BMI088 ─SPI2─► IMUTask(100Hz) 读原始值并换算
                 └► ATTITUDETask(200Hz) Mahony → roll/pitch/yaw → 1Hz 打印
```

### ④ 遥测

```
各任务公共快照（g_remote / g_last_rx_tick / g_app_out）
   ▼ TelemetryTask(5Hz，osPriorityLow)
USART1 → bsp_uart_printf("st=%d tg=%.0f rpm=%d cmd=%d fault=0x%lX rc=%d ch2=%d\r\n", ...)
```

### 任务表

| 任务 | 优先级(CMSIS) | 栈 | 周期/触发 | 职责 |
|---|---|---|---|---|
| TelemetryTask | Low (8) | 1 KB | 200 ms | 遥测输出 |
| LEDTask | Normal (24) | 1 KB | 100 ms | 按状态/模式显示灯语 |
| IMUTask | AboveNormal (32) | 2 KB | 100 ms | 读 BMI088 并换算 |
| PIDTask | AboveNormal (32) | 2 KB | 10 ms | 状态机 + PID + 电流输出 |
| CANTxTask | AboveNormal (32) | 2 KB | 1 ms | 组帧并发送电流指令 |
| CANRxTask | High (40) | 1 KB | 队列事件 | 解析反馈、刷新时间戳 |
| ATTITUDETask | AboveNormal (32) | 2 KB | 5 ms | Mahony 解算 |
| RemoteTask | High (40) | 2 KB | 队列事件 | DBUS 解码 + 快照 |

设计要点：

- 事件/IO 密集任务优先级高（CANRx、Remote）；
- 周期性控制任务中等（PID、ATTITUDE、CANTx）；
- 打印/装饰任务最低（Telemetry、LED）；
- 周期任务全部用 `osDelayUntil()` 绝对延时，避免累积误差。

### 共享数据与保护

| 数据 | 写者 | 读者 | 保护方式 |
|---|---|---|---|
| `g_remote` | RemoteTask | `Remote_GetData()` 调用者 | 临界区整体拷贝 |
| `motor1.feedback` | CANRxTask | PIDTask、遥测 | 单写多读，字段对齐访问 |
| `motor1.target_current` | PIDTask（`SetCurrent`） | CANTxTask | 单写单读 |
| `g_last_rx_tick` | CANRxTask | PIDTask | volatile 单值 |
| `g_app_out` | PIDTask | TelemetryTask | 临界区快照 |
| `can_rxQueue` / `remote_rxQueue` | ISR | 任务 | CMSIS 队列（按值拷贝） |

原则：**事件走队列，状态走快照，临界区只保护"拷贝"**；ISR 只入队/计数，绝不做解析或打印。

---

## 6. 状态机（6.5 安全策略）

状态：`APP_INIT → APP_IDLE → APP_RUN / APP_FAULT`；运行模式：`SPEED / POSITION / ESTOP`

| 当前 | 条件 | 下一状态 | 输出 |
|---|---|---|---|
| INIT | 第一拍 | IDLE | 零输出 |
| IDLE | `enable` 上升沿 且 无故障 | RUN | 开始闭环（按当前 s2 模式） |
| IDLE | `enable` 已为高（上电就在使能位） | IDLE | 不启动 |
| RUN | 遥控失联 / 电机反馈丢失 / 过温 / **s2=急停** | FAULT | 零输出 |
| RUN | `enable` 回到 0 | IDLE | 零输出 |
| FAULT | 故障消失 **且** `enable` 重新出现上升沿 | RUN | 重新闭环 |

- **上升沿检测**：`cmd->enable && !ac->enable_prev`，`enable_prev` 在每拍末尾更新；
- **FAULT 锁存**：故障消失不自动恢复，必须"先松再按"；
- **输出安全**：`app_out_t` 先写零（target=0、pid_enable=false），只有 RUN 分支才改写；
- **故障原因**：`fault_reason` 位标志（`0x1` 遥控失联、`0x2` 电机反馈丢失、`0x4` 过温、`0x8` 急停）可叠加；
- **模式**：`app_cmd` 把 s2 映射为 `app_cmd_t.mode`；`mode` 只在 RUN 时生效（IDLE/FAULT 保持上一次值）；
- **无扰切换**：进入 RUN 或从速度切到位置时，先将 `target_angle = 当前角度`（并钳制），之后才跟随摇杆；
- **软限位**：位置模式目标角度钳制 ±80°；
- **卷绕**：位置误差用 `GM6020_AngleDiffDeg` 归一化到 ±180°，取最短路径。

> ⚠️ 拨杆**物理位置与数值**（上/中/下 ↔ 1/2/3）的对应关系需在遥控器上实测确认：
> 代码宏 `APP_RC_ENABLE_SW` 与 `app_cmd.c` 的 mode 映射都要按实测结果核对。

遥测示例：

```
state=2 target_rpm=100 target_angle=0.0 actual_angle=152.4 rpm=98 target_current=214 fault=0x0 remote_control=1 mode=0
```

`state`：0/1/2/3 = INIT/IDLE/RUN/FAULT；`mode`：0/1 = SPEED/POSITION；`fault=0x8` 表示 s2 急停。

---

## 7. 关键设计决策

1. **Component 零 HAL 依赖** → 能在 PC 上编译、单测（130 条断言）；协议/算法改动不依赖硬件即可验证。
2. **ISR 只做搬运** → 中断里只 `osMessageQueuePut(..., timeout=0)` / 计数；解析、打印、控制都在任务里。避免中断延时和阻塞。
3. **队列传事件，快照传状态** → CAN/DBUS 帧用队列（一帧都不能丢）；`g_remote`/`g_app_out` 用"结构体 + 临界区拷贝"（只要最新值）。
4. **电机对象化** → `GM6020_t` 打包身份/指令/反馈/健康状态；多电机只是对象数组（`motors[]`）和 `PackFrame` 的槽位计算。
5. **fail-safe 优先** → 输出默认零；失联/超时/过温一律撤使能；异常输出带原因位，便于遥测定位。
6. **使能上升沿 + FAULT 锁存** → 防上电误启动，也防"故障自行恢复后突然启动"。
7. **指令源适配层 `app_cmd`** → 应用层只认 `app_cmd_t`（目标/使能/在线），不认 DBUS；换输入源只需新写适配。
8. **CubeMX 参数被重置的教训** → 关键队列（`can_rxQueue`）改为 USER CODE 里手动创建（`sizeof(CAN_RX_t)`），UART5/FDCAN 参数写入 `.ioc` 并在每次 Generate 后核对；FDCAN 引脚曾默认在 PA11/PA12（USB），实际应为 PD0/PD1。
9. **调试设施保留但降噪** → CAN 错误计数（TEC/CEL/PSR）、UART 错误回调重挂接收、`g_last_rx_tick` 超时互锁；临时打印全部节流或移入遥测任务。

---

## 8. 构建、烧录与主机测试

### 固件构建

使用 STM32CubeCLT 的 CMake + arm-none-eabi 工具链（CLion 同级配置）：

```powershell
cmake --build build\Debug
```

产物：`build\Debug\projectneo.elf`（FLASH 约 85 KB / 1 MB）。

### 烧录

CLion 使用 ST-Link + OpenOCD（`tools/openocd/stm32h723.cfg`）；命令行可从日志复现：

```
program build/Debug/projectneo.elf verify reset exit
```

### 主机单元测试（不需要板子）

```bat
cd D:\firsttry\projectneo
build_test.bat
```

| 测试 | 文件 | 断言数 |
|---|---|---|
| PID | `TEST/test_pid.c` | 14 |
| 姿态 | `TEST/test_attitude.c` | 11 |
| GM6020 | `TEST/test_gm6020.c` | 34 |
| 遥控（DBUS） | `TEST/test_remote.c` | 20 |
| 状态机 | `TEST/test_app_control.c` | 51 |
| **合计** | | **130** |

### 板上验证步骤（6.5）

1. **上电时 s1 先不在使能位**（上升沿规则），看到 `state=1`（IDLE 橙灯）；
2. 手转电机轴，确认 `actual_angle` 变化；记下方向；
3. s2=速度（按实测档位），s1 拨下 → `state=2 mode=0`；推左摇杆上下 → `rpm` 跟随；
4. s2=位置，s1 回中再拨下 → `state=2 mode=1`（蓝灯）；切模式那一拍 `target_angle=当前角度`（无扰）；
5. 推左摇杆左右小角度（±10°）→ `actual_angle` 向 `target_angle` 靠近；若发散，检查角度方向符号；
6. s2=急停 → `state=3 fault=0x8`、`target_current=0`、红灯闪；恢复需 s1 先松再拨；
7. 关遥控器 → 200 ms 内 `state=3 fault=0x1`、`remote_control=0`；
8. 拔 CAN → 电机反馈超时 `fault=0x2`，输出归零。

> 板上测试记录见 `TEST_LOG.md`。遥测 `mode` 只在 RUN 时更新，IDLE/FAULT 下拨 s2 不会改变它。

---

## 9. 已验证结果（摘要）

| 项目 | 结果 |
|---|---|
| CAN/GM6020 反馈与电流模式 | 通过（详见 TEST_LOG 第 6.1 节） |
| 遥控 DBUS 接收与解包 | 通过（UART5 实测 8E1；手册写 8E2） |
| 姿态解算 | 静态水平 roll/pitch < 1°；倾角跟随正常；yaw 无磁力计会漂 |
| PID 开环标定 | 电流码 600 → 约 330 rpm（K≈0.55 rpm/code） |
| 速度/位置模式状态机 | 主机测试 51 条通过（含急停锁存、无扰切换、±80° 限幅） |
| 位置模式板上验证 | **待做**（需电机；角度方向、外环参数待实测） |
| 主机单测 | 130/130 通过 |

（其余实测数据以 `TEST_LOG.md` 为准，本节随测试更新。）

---

## 10. 已知限制与后续计划

- **位置模式板上验证**：串级位置环已实现并通过主机测试，但角度方向、外环参数（kp_pos=3，ki=0）尚未在真机整定。
- **拨杆档位映射待确认**：DR16 的 S1/S2 数值 1/2/3 与物理上/中/下的对应关系需实测；代码中 `APP_RC_ENABLE_SW` 和 mode 映射按当前约定（s1 下位=3 使能，s2 1=速度 2=位置 3=急停）编写，需按实测核对。
- **指令源抽象**：`app_cmd` 目前只有遥控适配；后续可加串口/上位机适配，或升级为 `cmd_source_t` 接口。
- **PID 真机整定**：数据已有一组初值（kp=3, ki=0.4），位置环 kp_pos=3 也有待整定。
- **看门狗/参数保存**：尚未接入 IWDG、未做参数掉电保存。
- **CAN 多电机**：`PackFrame` 支持同组 4 台，当前主循环只挂了一台；加电机只需扩充 `motors[]`。

---

## 11. 文档索引

| 文件 | 内容 |
|---|---|
| [`TEST_LOG.md`](TEST_LOG.md) | 逐章测试记录：现象→假设→证据→修复 |
| [`docs/INTERVIEW_QA.md`](docs/INTERVIEW_QA.md) | 面试 Q&A：按框架/外设/RTOS/控制/调试分类，含真实踩坑 |

---

## 12. 编写约定

- 所有共享结构体在头文件注释字段含义与"谁写谁读"；
- 组件返回 `0` 成功 / 非 0 失败（或用 `bool`），调用方一律检查；
- 不允许在 ISR 里 `printf`、延时或做阻塞调用；
- 每次 CubeMX Generate 后检查 `.ioc` 关键参数与生成代码是否一致。
