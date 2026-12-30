# projectneo —— STM32H723 + FreeRTOS 电控框架

RoboMaster 电控二阶段项目。目标是一个能看懂、能上手、能扩展的 C 语言嵌入式控制框架。

当前版本的主要状态：

- 主控：STM32H723VGT6，Cortex-M7，FreeRTOS（CMSIS-RTOS2，tick 1 kHz，heap 32 KB）；
- 工具链：STM32CubeMX + CMake + arm-none-eabi-gcc + OpenOCD/ST-Link；
- 当前应用：遥控器控制一台 GM6020，速度模式和位置模式闭环，统一安全状态机；
- 主机测试：8 个测试程序，181 条断言；
- 分层：Core / BSP / Module / Component / Application。

> 第 13、14 节是留给我自己的答题区。题目来自《电控组二阶段 开发框架实践》，答案区域暂不填写，不属于框架接口说明。

---

## 1. 快速开始

### 1.1 环境依赖与准备

- 开发板：达妙 DM-MC02，主控 STM32H723VGT6；
- 固件工程：STM32CubeMX 生成的 CMake 工程；
- 编译：CMake ≥ 3.22、Ninja、arm-none-eabi-gcc；
- 烧录/调试：OpenOCD + ST-Link；当前 `tools/openocd/stm32h723.cfg` 使用 `stlink-dap.cfg`，如果换 DAP-Link 需要修改接口配置；
- 主机测试：CMake + GCC，不需要开发板；
- STM32CubeMX：只有在修改 `.ioc` 或外设配置时才需要，正常拉取后编译不需要重新生成。

先确认工具在 `PATH` 中，或者在 IDE 的 CMake 工具链配置里能找到：

```powershell
cmake --version
ninja --version
arm-none-eabi-gcc --version
openocd --version
gcc --version
```

`openocd` 烧录时必须有，`gcc` 主机测试时必须有。使用 STM32CubeCLT 时，它自带的 CMake、Ninja 和 GNU-tools-for-STM32 目录需要加入当前终端的环境；改完 PATH 后要重新打开终端。使用 CLion 时，可以在工具链设置里指定这些路径。

仓库本身不依赖作者电脑上的项目路径：

- `CMakePresets.json` 使用相对路径 `${sourceDir}`；
- `cmake/gcc-arm-none-eabi.cmake` 使用工具链命令和相对路径；
- `build/`、`TEST/build/` 在 `.gitignore` 中，不随仓库提交；
- `build/` 里的 `CMakeCache.txt` 可能记录本机工具路径，这只是本地缓存；
- `TEST_LOG.md` 里的历史调试路径只是过程记录，不参与构建。

### 1.2 拉取、配置和编译

拉取仓库：

```powershell
git clone https://github.com/smg24tmv6g-hue/project-NEO.git
cd project-NEO
```

使用仓库自带的 preset 配置并构建：

```powershell
cmake --preset Debug
cmake --build --preset Debug
```

生成固件：

```text
build/Debug/projectneo.elf
```

如果不用 preset，等价的核心配置是：

```powershell
cmake -S . -B build/Debug -G Ninja `
  -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake `
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build/Debug
```

如果改了 `.ioc` 或外设配置，先在 STM32CubeMX 中重新生成代码，再确认任务入口、队列和 BSP 初始化没有被覆盖。

### 1.3 烧录

先连接 ST-Link 并给板子接 USB-C 供电，然后在仓库根目录执行：

```powershell
openocd -f tools/openocd/stm32h723.cfg `
  -c "program build/Debug/projectneo.elf verify reset exit"
```

如果不使用命令行，也可以在 CLion 中选择 `Debug` preset，使用 OpenOCD 运行配置烧录。当前配置针对 ST-Link；换 DAP-Link 时需要修改 `tools/openocd/stm32h723.cfg` 里的接口配置。

### 1.4 主机测试

推荐用 CMake/CTest，适合不依赖具体 IDE 的环境。需要本机有一个支持 C11 的 C 编译器和 Ninja：

```powershell
cmake -S TEST -B TEST/build -G Ninja -DCMAKE_C_COMPILER=gcc
cmake --build TEST/build
ctest --test-dir TEST/build --output-on-failure
```

旧的 Windows 批量脚本仍可用，但要求 `gcc` 已经在 `PATH` 中：

```bat
build_test.bat
```

主机测试脚本里的编译器使用 `gcc`，不再写死作者电脑上的绝对路径。当前 CTest 显示 `8/8`，表示 8 个测试程序；每个程序内部还打印自己的断言数。当前合计为 181 条断言，详见第 10 节。

### 1.5 上电后的安全操作顺序

本机实测的拨杆映射如下（换遥控器后应重新实测）：

| 物理拨杆 | 位置 | 作用 |
|---|---|---|
| 左拨杆 | 上 / 中（值 1） | 使能 ON |
| 左拨杆 | 下（值 0） | 使能 OFF |
| 右拨杆 | 上（值 2） | 模式：速度 |
| 右拨杆 | 中（值 3） | 模式：位置 |
| 右拨杆 | 下（值 1） | 模式：急停 |

推荐流程：

1. 上电前把左拨杆放在下方（关闭），右拨杆放在上或中；
2. 串口 115200 查看遥测，进入 `IDLE`；
3. 把左拨杆拨到上或中，产生使能上升沿，进入 `RUN`；
4. 速度模式由左摇杆 ch3 控制目标转速，位置模式由 ch3 控制相对参考角；
5. 右拨杆拨到下，进入急停/故障；
6. 故障锁存后先松开使能，再重新拨上；不要指望故障自动恢复。

### 1.6 状态灯与蜂鸣器

| 状态 | LED | 蜂鸣器 |
|---|---|---|
| INIT | 黄色闪烁（255,255,0） | — |
| IDLE | 橙色常亮（230,116,0） | — |
| RUN · 速度 | 蓝色常亮（0,160,255） | — |
| RUN · 位置 | 紫色常亮（133,0,255） | — |
| FAULT | 红色/绿色交替闪烁 | 每秒一声 |

### 1.7 遥测

USART1，115200 8N1，5 Hz。典型输出：

```text
state=2 target_rpm=0 target_angle=117.4 actual_angle=117.4 rpm=0 target_current=0 motor_online=1 fault=0x0 remote_control=1 mode=0
```

| 字段 | 含义 |
|---|---|
| `state` | 0=INIT，1=IDLE，2=RUN，3=FAULT |
| `mode` | 0=速度，1=位置；急停由故障位表示 |
| `target_rpm` / `rpm` | 速度目标 / 实际转速 |
| `target_angle` | 位置模式的绝对目标角；速度模式显示当前角 |
| `actual_angle` | GM6020 反馈角，0~360° |
| `target_current` | 下发的电流码，±16384 对应 ±3 A |
| `fault` | 0x1 遥控失联、0x2 电机丢失、0x4 过温、0x8 急停 |
| `remote_control` | 遥控帧是否有效 |
| `motor_online` | 电机反馈是否新鲜（100 ms 超时） |
| `imu_ok` | IMU 数据是否有效 |
| `roll/pitch/yaw` | 姿态角，单位度 |

---

## 2. 目录与分层

```text
Core/                       CubeMX 生成：main.c、启动代码、中断、RTOS 配置
BSP/                        总线和板级外设：UART / CAN / SPI / PWM / GPIO / TIME
Module/                     设备和服务模块：BMI088 / IMU / LED / BUZZER / REMOTE_UART
Component/                  可复用组件和纯逻辑：
  MOTOR/
    Motor/                  统一电机接口 motor_t / motor_operations_t
    Divers/GM6020/          GM6020 适配层和协议实现
  Algorithm/
    PID/                    PID 算法
    Mahony/                 姿态解算
  REMOTE/                   DBUS 解码
  ENCODE_WS2812/            WS2812 位编码
Application/                应用层：
  app_init/                 上电初始化的两个阶段
  app_types/                应用共享类型
  app_cmd/                  遥控数据到应用指令的映射
  app_safety/               安全状态机
  app_tasks/                服务任务和 MotorTask
TEST/                       8 个主机测试程序和 CMake/CTest 配置
tools/openocd/              OpenOCD 配置
projectneo.ioc              CubeMX 工程
TEST_LOG.md                 调试与测试记录
```

当前架构的关键点：

- `Component` 是纯逻辑：不 include HAL、不依赖 RTOS，尽量能在 PC 上单独编译测试；
- `BSP` 只封装外设事务，不理解 GM6020 帧、遥控协议或安全策略；
- `Module` 组合 BSP 和算法，提供设备级服务，例如 IMU 的融合和开关灯；
- `Application` 负责启动、任务调度、状态判断和控制策略；
- `Component/MOTOR` 已经通过函数指针表实现电机对象的多态，不再把电机协议写死在 CAN 任务里。

目前仍有少量边界需要后续整理，见第 9 节。

---

## 3. 模块职责与关键接口

| 模块 | 作用 | 边界 |
|---|---|---|
| `BSP/UART` | USART1 调试串口；UART5 通用接收回调入口 | 不解析 DBUS |
| `BSP/CAN` | FDCAN 初始化、发送、接收帧入队 | 不解析电机协议 |
| `BSP/SPI` | SPI2/SPI6 的发送和收发 | 不决定传感器寄存器 |
| `BSP/PWM` | PWM 启停、频率、占空比 | 不决定蜂鸣器何时响 |
| `BSP/GPIO` | IMU 片选等 GPIO 事务 | 不做业务判断 |
| `BSP/TIME` | 毫秒时间、毫秒延时 | 不提供复杂调度 |
| `Module/REMOTE_UART` | 维护 UART5 的 18 字节接收缓冲，接收后交给队列 | 不解析通道值 |
| `Module/BMI088` | BMI088 初始化和原始/物理量读取 | 不融合姿态 |
| `Module/IMU` | BMI088 + Mahony 融合，提供快照 | 不决定打印或控制 |
| `Module/LED` | WS2812 显示颜色 | 不决定灯语 |
| `Module/BUZZER` | 蜂鸣器发声和 tick | 不决定报警策略 |
| `Component/REMOTE` | 18 字节 DBUS 帧解码 | 不收发串口 |
| `Component/Algorithm/PID` | 位置式 PID、限幅、抗饱和 | 不绑电机型号 |
| `Component/Algorithm/Mahony` | 六轴姿态更新和欧拉角输出 | 不读传感器 |
| `Component/MOTOR` | 统一电机接口和驱动分发 | 不直接操作 CAN，发送交给上层回调 |
| `Component/ENCODE_WS2812` | RGB 到 WS2812 位流编码 | 不发送 SPI |
| `Application/app_init` | 上电初始化和 RTOS 对象初始化 | 不做周期控制 |
| `Application/app_cmd` | 遥控器输入映射为 `app_cmd_t` | 不做安全状态判断 |
| `Application/app_safety` | 状态机、故障锁存、输出许可 | 不计算 PID |
| `Application/app_tasks` | 服务任务、CAN 收发、遥测、IMU 调度、MotorTask | 不访问具体电机协议寄存器 |

### 3.1 统一电机接口

`motor_t` 是所有电机对象的公共基类，第一个操作表指针 `ops` 相当于 C 语言里的虚函数表：

```c
typedef struct {
    int (*set_current)(motor_t *m,float current_pu);
    int (*on_can_rx)(motor_t *m,uint32_t can_id,const uint8_t *data,uint8_t len);
    int (*tx_group)(motor_t *const motors[],uint8_t count,motor_send_fn send,void *ctx);
} motor_operations_t;

struct motor {
    const motor_operations_t *ops;
    uint8_t id;
    motor_feedback_t feedback;
    bool online;
    uint32_t last_rx_tick;
};
```

主要接口：

```c
int motor_set_current(motor_t *m,float current_pu);
int motor_on_can_rx(motor_t *m,uint32_t can_id,const uint8_t *data,uint8_t len);
int motor_tx_all(motor_t *const motors[],uint8_t count,
                 motor_send_fn send,void *ctx);
int motor_rx_all(motor_t *const motors[],uint8_t count,
                 uint32_t can_id,const uint8_t *data,uint8_t len,
                 uint32_t now_tick);
```

约定：

- `current_pu` 归一化到 `[-1,1]`，GM6020 内部换算成原始电流码；
- `motor_tx_all` 按 `ops` 指针分组，不同型号分别调用自己的 `tx_group`；
- `motor_rx_all` 遍历列表调用各型号的 `on_can_rx`；命中某台电机后，由通用层更新该电机的 `online` 和 `last_rx_tick`；
- 单次最多处理 `MOTOR_MAX_MOTORS`（16）台电机；
- GM6020 适配层对象为 `motor_gm6020_t`，初始化函数为 `motor_gm6020_init()`。

### 3.2 GM6020 驱动

```c
typedef struct {
    motor_t base;
    GM6020_t gm6020;
} motor_gm6020_t;

void motor_gm6020_init(motor_gm6020_t *m,uint8_t id);
```

GM6020 的原始协议函数（初始化、解析、组帧、角度换算）放在 `Component/MOTOR/Divers/GM6020/register_gm6020.c/.h`，作为驱动内部协议和测试对象使用；上层应优先使用统一 `motor_*` 接口。

### 3.3 应用初始化和电机访问

```c
/* app_init.h */
void app_init_hw(void);
void app_init_rtos(void);

/* app_tasks.h */
void App_MotorInit(void);
uint8_t App_GetMotorCount(void);
motor_t *App_GetMotor(uint8_t index);
bool Remote_GetData(Remote_t *out);
```

当前应用只配置了一台 GM6020，`App_GetMotorCount()` 为 1，`App_GetMotor(0)` 返回它的 `motor_t *`。

### 3.4 安全状态机

```c
typedef enum {
    APP_INIT,
    APP_IDLE,
    APP_RUN,
    APP_FAULT
} app_state_t;

typedef struct {
    bool enable_req;
    bool estop;
    bool cmd_online;
    bool motor_online;
    bool over_temp;
} app_safety_in_t;

typedef struct {
    app_state_t state;
    bool output_enable;
    uint32_t fault_reason;
} app_safety_out_t;
```

`APP_Safety_Step()` 只判断输出许可，不负责速度/位置控制。当前只有 `MotorTask` 调用它。

### 3.5 IMU 接口

```c
typedef struct {
    float roll_deg;
    float pitch_deg;
    float yaw_deg;
    float acc_mg[3];
    float gyro_dps[3];
    uint32_t update_ms;
    bool valid;
} imu_data_t;

int IMU_Init(void);
int IMU_Update(float dt);
bool IMU_GetData(imu_data_t *out);
```

`acc_mg` 单位毫克，`gyro_dps` 单位度每秒，姿态角单位度；`IMU_GetData` 用临界区复制快照。

### 3.6 PID 接口

```c
void pid_init(pid_ctrl_t *p,float kp,float ki,float kd,
              float out_min,float out_max,float i_min,float i_max);
float pid_update(pid_ctrl_t *p,float target,float feedback,float dt);
void pid_reset(pid_ctrl_t *p);
```

PID 是独立的纯算法组件，不和具体电机型号绑定。

---

## 4. 启动顺序、任务和数据流

### 4.1 启动顺序

```text
CubeMX 外设初始化
    ↓
app_init_hw()
    UART / 蜂鸣器 / LED / IMU / 电机初始化
    ↓
CubeMX 创建 remote_rxQueue
    ↓
app_init_rtos()
    UART 互斥量 / CAN 队列 / CAN 初始化 / 遥控接收启动
    ↓
创建 RTOS 任务
    ↓
osKernelStart()
```

之所以拆成两个初始化函数，是因为 `app_init_hw()` 在队列和任务对象创建前执行，而 `app_init_rtos()` 依赖已经创建的 `remote_rxQueue`。不要把两者随意合并。

### 4.2 任务表

| 任务 | 优先级（CMSIS） | 栈（word） | 周期/触发 | 职责 |
|---|---|---|---|---|
| `LED_BUZZERTask` | Normal | 256 | 10 ms | 灯语、蜂鸣器 |
| `MotorTask` | AboveNormal | 512 | 10 ms | 安全状态机、模式控制、PID、电流下发 |
| `CANTxTask` | AboveNormal | 512 | 1 ms | 调用 `motor_tx_all` 发送控制帧 |
| `CANRxTask` | High | 512 | `can_rxQueue` | 取出 CAN 帧，调用 `motor_rx_all` 解析 |
| `ATTITUDETask` | AboveNormal | 512 | 5 ms | 调 `IMU_Update()` |
| `RemoteTask` | High | 512 | `remote_rxQueue` | DBUS 解码、维护 `g_remote` 快照 |
| `TelemetryTask` | Low | 512 | 200 ms | 5 Hz 串口遥测 |

### 4.3 遥控到电机

```text
UART5 中断
  -> remote_rxQueue

RemoteTask
  -> Remote_Decode
  -> g_remote 快照

MotorTask
  -> App_CmdFromRemote
  -> APP_Safety_Step
  -> 速度/位置模式 PID
  -> motor_set_current

CANTxTask
  -> motor_tx_all
  -> GM6020 tx_group
  -> GM6020_PackFrame
  -> bsp_can_send
```

### 4.4 电机反馈

```text
GM6020 反馈帧
  -> FDCAN RxFIFO0 中断
  -> can_rxQueue

CANRxTask
  -> motor_rx_all
  -> 各型号 ops->on_can_rx
  -> 更新 feedback
  -> 通用层更新 online / last_rx_tick

MotorTask
  -> 读取在线状态和反馈
  -> 100 ms 无反馈则进入 FAULT（0x2）
```

当前保留“中断入队、任务解析”的方式：中断只负责把 CAN 帧放入队列，`CANRxTask` 再解析。

### 4.5 IMU 与遥测

```text
BMI088
  -> Module/IMU
  -> Mahony
  -> ATTITUDETask 5 ms 调 IMU_Update

MotorTask 状态
  -> MotorTask_GetStatus()
  -> TelemetryTask / LED_BUZZERTask
```

### 4.6 共享数据

- `g_remote`：RemoteTask 写，`Remote_GetData()` 用临界区整体拷贝；
- `g_status`：MotorTask 用临界区写，`MotorTask_GetStatus()` 用临界区读；
- `motor->feedback`：CANRxTask 写，MotorTask/TelemetryTask 读；当前按“最新反馈”使用，没有额外的完整帧快照锁；
- `motor->online/last_rx_tick`：由 `motor_rx_all` 在匹配到反馈时更新；
- `can_rxQueue`、`remote_rxQueue`：ISR 入队，任务取出。

---

## 5. 安全状态机

状态：`APP_INIT -> APP_IDLE -> APP_RUN / APP_FAULT`。

故障位：

| 位 | 名称 | 含义 |
|---|---|---|
| 0x1 | `APP_FAULT_CMD_LOST` | 遥控/指令源离线 |
| 0x2 | `APP_FAULT_MOTOR_LOST` | 电机反馈超时 |
| 0x4 | `APP_FAULT_OVER_TEMP` | 电机过温 |
| 0x8 | `APP_FAULT_ESTOP` | 急停 |

状态行为：

| 当前状态 | 条件 | 下一状态 |
|---|---|---|
| INIT | 首拍无故障 | IDLE |
| INIT | 首拍有故障 | FAULT |
| IDLE | 有故障 | FAULT |
| IDLE | 使能上升沿且无故障 | RUN |
| IDLE | 上电时使能已经为高 | 保持 IDLE，不自动启动 |
| RUN | 任一故障 | FAULT |
| RUN | 使能撤回 | IDLE |
| FAULT | 故障消失且使能重新出现上升沿 | RUN |

规则：

- 输出默认关闭，只有 `APP_RUN` 才允许输出；
- 非 RUN 时 `MotorTask` 把电流写成 0，并复位两个 PID；
- FAULT 会锁存，故障消失不会自动恢复，必须重新制造使能上升沿；
- 当前使能判断使用 `enable_req` 的上升沿，避免上电时摇杆已经使能就直接转动；
- 当前 `MotorTask` 只使用第一台电机的在线和过温状态；以后接多台电机时，需要在安全输入里明确哪些电机是必需的。

---

## 6. 遥控与运动控制

### 6.1 遥控器映射（本机实测）

| 摇杆轴 | 通道 |
|---|---|
| 右摇杆左右 | ch0 |
| 右摇杆上下 | ch1 |
| 左摇杆左右 | ch2 |
| 左摇杆上下 | ch3 |

| 字段 | 物理拨杆 | 值 | 用途 |
|---|---|---|---|
| `sw[0]` | 右拨杆 | 2=上，3=中，1=下 | 速度 / 位置 / 急停 |
| `sw[1]` | 左拨杆 | 1=上/中，0=下 | 使能 |

当前映射：

- 速度通道和位置通道都使用 ch3；
- 速度目标为归一化值 × 200 rpm；
- 位置输入乘以 90°，`MotorTask` 再限幅到相对参考角 ±80°；
- 左拨杆上/中使能，下关闭；
- 右拨杆非 2/3 时对应 `APP_MODE_ESTOP`。

### 6.2 已知遥控器异常

这台遥控器的 ch2 右半侧行程只有约 1172，左拨杆上/中输出相同的值 1，与常见标准 DR16 不完全一致。因此当前代码做了兼容处理：

- 位置角先使用 ch3；
- `Remote_Decode` 的校验范围允许这台设备的实际输出；
- 更换标准遥控器或修好 ch2 后，需要重新实测通道、拨杆值和校验范围，并同步修改 `app_cmd` 和测试。

### 6.3 速度环

`MotorTask` 中：

```c
pid_init(&pid_speed,6.0f,0.1f,0.1f,-2000.0f,2000.0f,-2000.0f,2000.0f);
```

- 位置式 PID，周期 10 ms，`dt` 使用实际调度时间并做上下限保护；
- 输出限幅 ±2000，积分限幅 ±2000；
- 速度模式：`target_rpm = 遥控归一化值 × 200`。

### 6.4 位置环

```c
pid_init(&pid_position,3.0f,0.0f,0.0f,-100.0f,100.0f,-20.0f,20.0f);
```

- 位置外环输出目标转速，速度内环输出电流；
- 位置误差使用 `GM6020_AngleDiffDeg()` 卷绕到 ±180°；
- 进入位置模式时记录当前角度作为参考角，之后输出“参考角 + 相对偏移”；
- 当前位置外环 `ki=0`，位置阶跃参数还需要继续整定；
- 位置参考无扰、相对 ±80° 限幅、速度/位置切换逻辑都在 `MotorTask` 中。

---

## 7. IMU 与姿态

- `Module/BMI088` 通过 SPI2 读取三轴加速度和三轴角速度；
- `Module/IMU` 把 BMI088 数据交给 `Component/Algorithm/Mahony` 融合；
- `ATTITUDETask` 每 5 ms 调用一次 `IMU_Update()`；
- `TelemetryTask` 每秒打印 5 次姿态角；
- `IMU_GetData()` 返回快照，`valid` 表示最近一次更新是否有效。

当前 BMI088 初始化顺序需要特别注意：软复位后要先做一次寄存器哑读，再按正确顺序配置 `PWR_CTRL` 和 `PWR_CONF`，否则会出现初始化标志不匹配。具体过程见 `TEST_LOG.md`。

yaw 没有磁力计，会随时间漂移；目前没有额外姿态融合或零偏校准。

---

## 8. 电机框架与扩展

### 8.1 当前设计

电机控制链路已经改为对象和函数指针表：

- 公共基类：`motor_t`；
- 操作表：`motor_operations_t`（相当于 C 的虚函数表）；
- 具体型号对象：如 `motor_gm6020_t`，第一个成员必须是 `motor_t base`；
- 应用层通过 `motor_t *` 操作所有电机；
- `motor_tx_all()` 按 `ops` 分组发送，`motor_rx_all()` 逐个分发解析；
- 当前应用电机列表只放了一台 GM6020，但通用驱动接口已经支持多台。

### 8.2 加一台同型号 GM6020

当前 `Application/app_tasks/app_tasks.c` 里只配置了一台电机。以后增加第二台时，需要：

1. 增加 `static motor_gm6020_t motor2;`；
2. 把 `&motor2.base` 加入 `motor_list`；
3. 在 `App_MotorInit()` 中初始化它的 ID；
4. CANTx/CANRx 已经使用 `App_GetMotorCount()`，会随列表自动处理；
5. 在 `MotorTask` 中决定第二台是否参与控制；
6. 如果第二台是必需电机，更新安全输入，让缺机/过温能进入 FAULT；
7. 遥测和测试按需要补充第二台的状态。

关键原则：**列表里放着电机，不等于它自动进入控制和安全判断。** 一个被系统视为必需的电机必须明确参与在线判断；不需要的电机不要挂在控制列表里。

### 8.3 加一个新型号电机

在 `Component/MOTOR/Divers/<型号>/` 下实现：

- 型号协议解析和组帧；
- `motor_t base` 对象；
- `ops->set_current`；
- `ops->on_can_rx`；
- `ops->tx_group`；
- 初始化函数。

然后把新驱动源文件加入 `Component/MOTOR/CMakeLists.txt`，在应用层创建对象、初始化、加入 `motor_list`。CANTx/CANRx 任务不需要知道具体型号。

如果新电机需要位置模式、速度模式或特殊控制帧，需要扩展公共电机接口或驱动能力；当前公共接口的核心仍是电流控制。

需要注意：

- 同一根 CAN 线上的电机反馈 ID 不能冲突；
- GM6020 与 M3508 的反馈 ID 范围存在重叠，混装前要确认 ID 或改用不同 CAN 总线；
- 当前只有一条 CAN 总线，驱动没有总线实例参数；
- 当前驱动目录名是 `Divers`，这是历史拼写，后续统一改成 `Drivers` 时要同步修改 CMake 和 include。
- `MotorTask` 目前仍直接使用 `GM6020_AngleDiffDeg()`；以后可以把角度卷绕函数移到通用 motor 工具，避免应用层依赖具体协议头。

### 8.4 电机缺失时怎么办

当前应用只配置一台实际连接的电机。如果以后代码配置两台、硬件只接一台，应该明确区分：

- **必需电机**：任意一台缺反馈，安全输入应变为离线，进入 FAULT；
- **可选电机**：不应该放入必需控制链，或者需要单独的 required/optional 标记；
- 不要用一台电机的反馈时间戳代表所有电机；
- 不要因为列表里存在某台电机就默认它在线。

`motor_rx_all` 已经能按电机分别更新在线状态；但 `MotorTask` 和 `app_safety` 当前仍然只有一个 `motor_online` 输入。增加到多电机控制时，这部分必须一起调整。

---

## 9. 已知边界与待办

这些是当前实现真实存在的限制：

- 应用层目前只控制一台 GM6020；多电机通用接口已经存在，但 `MotorTask` 和 `app_safety` 还没有多电机聚合逻辑；
- `app_safety` 只有一个 `motor_online` 输入，没有 required/optional 标记；
- 当前只有一条 CAN 总线；混用不同型号前要解决反馈 ID 重叠和多总线问题；
- 当前没有看门狗等功能；
- 模式级控制逻辑没有独立主机单测；原来的 `app_control` 集成测试已删除，现在主要靠 `app_safety`、`app_cmd`、电机/协议测试和上板验证；
- 位置环、速度环的阶跃/超调/静差数据仍需要补测和整定；
- `Application` 已经不再直接 include HAL 或调用 HAL 函数；时间通过 `bsp_time_ms()`，FDCAN 错误码通过 `bsp_can_get_error()` 读取。`app_tasks` / `app_cmd` 中仍存在 `../`、`../../` 风格的 include；
- `Application` 和 `Module/IMU` 仍直接使用 CMSIS-RTOS/FreeRTOS 的任务、队列和临界区接口，这是当前 RTOS 应用的分层选择；
- PA15 原按键 EXTI 回调已经删除；CubeMX 中如果还保留 PA15 的 EXTI 配置，对当前功能没有影响；
- 驱动目录 `Divers` 的拼写需要在后续统一；
- README 第 13、14 节是待填写区域，当前提交版本中答案为空。

---

## 10. 测试与验证

### 10.1 主机测试

当前 CTest 有 8 个测试程序，合计 181 条断言：

| 测试 | 文件 | 断言数 |
|---|---|---|
| PID | `TEST/test_pid.c` | 14 |
| Mahony | `TEST/test_mahony.c` | 11 |
| GM6020 协议 | `TEST/test_gm6020.c` | 34 |
| 电机统一接口 | `TEST/test_motor.c` | 34 |
| 遥控解码 | `TEST/test_remote.c` | 22 |
| WS2812 编码 | `TEST/test_ws2812.c` | 9 |
| 安全状态机 | `TEST/test_app_safety.c` | 25 |
| 遥控指令映射 | `TEST/test_app_cmd.c` | 32 |
| **合计** | | **181** |

`test_motor.c` 包含多电机接收测试，验证了：
- 同一帧只命中的电机更新反馈；
- 命中电机的 `online` 和 `last_rx_tick` 更新；
- 其他电机保持离线。

### 10.2 上板验证记录

历史记录见 [`TEST_LOG.md`](TEST_LOG.md)，包括：

- BMI088 初始化和姿态数据；
- GM6020 反馈与电流控制；
- 遥控器 DBUS 接收和实测映射；
- 电机在 `MotorTask` 重构后的转动验证；
- 调试过程中发现的问题和修复过程。

最近一次拆分 `app_init`、整理多电机接口后，建议再按第 1.5 节流程做一次上电确认。

### 10.3 还需要补的验证

- 速度环和位置环的阶跃响应、超调、稳态误差、调节时间；
- 遥控断联、电机反馈超时、急停、过温的完整实机路径；
- 多电机接入时缺机/过温聚合的安全策略；
- 更换标准遥控器后的通道和校验范围。

---

## 11. 考核要求对照

当前代码对二阶段主要功能的对应关系：

| 要求 | 当前实现 |
|---|---|
| 遥控控制目标转速，PID + 电机驱动闭环 | `app_cmd -> MotorTask -> PID -> motor_set_current -> CANTxTask` |
| 使能切换，未使能不能启动 | `app_cmd` 的 `enable`，`app_safety` 的使能上升沿 |
| 遥控断联、电机反馈超时安全处理 | `RemoteTask` / `MotorTask` 超时检查，非 RUN 输出 0，FAULT 锁存 |
| LED 指示状态 | `LED_BUZZERTask` 按 `MotorTask_GetStatus()` 快照显示 |
| 串口观察目标/实际/安全状态 | `TelemetryTask` 5 Hz 输出 |
| 模块分层和复用 | BSP / Module / Component / Application，主机测试和 CMake target |
| 测试记录 | 181 条主机断言 + `TEST_LOG.md` 上板记录 |

个人对每个思考题的补充说明放在第 13 节；个人对未来框架的想法放在第 14 节。

---

## 12. 第三方代码与参考资料

- STM32CubeMX 生成的 HAL、CMSIS-RTOS2、FreeRTOS 和启动代码：来源为 STM32CubeMX / ST 官方软件包，相关许可文件保留在 `Drivers/` 和 `Middlewares/` 中；
- GM6020/M3508/M2006 协议：参考 DJI RoboMaster 官方手册；
- DR16/DBUS 协议：参考 RoboMaster 遥控器资料及实测波形；
- BMI088 初始化和寄存器配置：参考 BMI088 数据手册和 Linux/PX4 驱动实现；
- Mahony 姿态解算：采用经典 Mahony 算法的 C 实现；
- PID、WS2812 编码、统一电机接口和本项目的 BSP/Application 代码：在本项目中实现。

如果后续引入额外开源库或复制了其他项目的代码，应在这里补充来源、许可和用途。

---

## 13. 学长留的思考题（我的回答）

下面保留《电控组二阶段 开发框架实践》中当前已做部分的“请思考”题目，共 36 题。

### 13.1 LED 和蜂鸣器（4.1）

#### 13.1.1

> 如果我们想让 LED 一边闪烁，一边执行其他任务，你打算如何实现？

**我的回答：** 一阶段考核结束后经学长建议学习了FreeRTOS操作系统 只要在CubeMX中创建LEDTask和其他Task 
操作系统就能使CPU分时复用 实现多任务快速切换的“并行”




#### 13.1.2

> 如果某个外设初始化失败，或者遥控器突然断联，你能否通过灯光及时反映这一状态？

**我的回答：** 可以让初始化函数的返回不同值来判断初始化是否成功 并通过返回值的判断修改led的颜色 使led成为真正意义上的信号灯




### 13.2 串口（4.2）

#### 13.2.1

> 喵板上用户可用的串口有哪些？你的代码要如何通用于这些串口？

**我的回答：** 用户可用串口有 USART1 和 UART5 USART1 给上位机调试打印 UART5 接遥控器接收机 我的 bsp_uart 用同一套收发接口 遥控接收单独放在 remote_uart 里




#### 13.2.2

> 阻塞、中断、DMA 分别有什么优缺点？在什么情况下应该使用哪种方式？

**我的回答：** 数据量较大时 DMA>中断>阻塞 应用难度：DMA>中断>阻塞 连续数据传输 DMA>中断>阻塞




#### 13.2.3

> 如果不知道一帧数据究竟有多长，我们要如何判断一次接收何时结束？

**我的回答：** 可以使用UART IDLE空闲中断 或者使用帧头帧尾校验 我使用的是以固定结束符“\r\n”判断一帧接收完成




#### 13.2.4

> 如果两个任务同时调用串口发送，或者上层处理速度赶不上接收速度，会发生什么？

**我的回答：** 两个任务同时调用串口或处理赶不上接收时 会导致数据错乱 字符交叉并行 产生丢数据的情况 
使用mutex互斥锁让两个任务交替使用便可解决




#### 13.2.5

> 你的这个“串口库”是否足够好用？是否满足日常调试和通信需求？

**我的回答：** 目前我的串口库已经容纳了UART1和UART5分别供上位机和遥控器使用 




### 13.3 CAN（4.3）

#### 13.3.1

> CAN 和串口有什么不一样？为什么不能用串口代替它？

**我的回答：** UART适用于点对点的通信 CAN适用于一条线上的多点通信 在实际的一台小车上 是由多台电机共同控制的
CAN的仲裁和错误检测能力更适用于这种场景




#### 13.3.2

> CAN ID 的作用是什么？过滤器应当如何配置？

**我的回答：** CANID可以使节点识别每帧报文的身份 在多个电机的情况下能决定电机的优先级 过滤器应该配置帧的类型 过滤的模式 匹配的FIFO





#### 13.3.3

> 多个设备共用总线时，如何区分它们？如果总线上一直收不到消息，你应该从哪些方面排查？

**我的回答：** 总线上的设备主要靠 CAN ID 区分 电机驱动里只解析自己 ID 的反馈帧 控制帧也按 ID 放槽 总线上一直没消息我会先查 CANH/CANL 接线、120Ω 终端电阻、供电和波特率 再看过滤器有没有放行、FDCAN 有没有启动、发送有没有进 FIFO 最后用逻辑分析仪或回环看总线上到底有没有波形




#### 13.3.4

> 如果以后需要支持多路 CAN，你的接口需要改动多少？

**我的回答：** 现在 BSP 里只写了 hfdcan1 和一条 can_rxQueue 多路 CAN 要改 BSP 的句柄、队列和回调分发 还要给 CAN 帧和电机对象加总线号 上层 motor_tx_all/motor_rx_all 基本不用改 但 CANRxTask 要知道这个帧是哪条总线来的




### 13.4 陀螺仪（4.4）

#### 13.4.1

> 陀螺仪读到的信息应当是什么单位的？应当使用什么数据类型？

**我的回答：** 陀螺仪读出来是角速度 我这边用 dps 底层原始数据是 int16 换算后存 float 加速度用 mg 存 float 姿态角用度




#### 13.4.2

> 上层代码应当如何获取这些信息？

**我的回答：** 上层不直接读 BMI088 寄存器 调 IMU_GetData(&imu) 拿一份快照 ATTITUDETask 每 5ms 调 IMU_Update 更新 valid 为 false 就说明当前数据不可用




### 13.5 操作系统（第 5 章）

#### 13.5.1

> 在 FreeRTOS 的任务里跑代码和定时器里有什么区别？

**我的回答：** 任务有自己的栈和优先级 可以阻塞等待和 osDelay 调度器会切到别的任务 定时器回调是在 FreeRTOS 的定时器服务任务里执行的 不能阻塞 也不适合放复杂计算




#### 13.5.2

> FreeRTOS 的多个任务为什么看起来像是“同时跑”的？

**我的回答：** 单核不是真的同时跑 是调度器靠 SysTick 快速切换任务 每个任务有自己的栈和上下文 看起来像并行




#### 13.5.3

> 这类实时操作系统是如何保证任务调度的实时性的？相比裸机的优点到底在哪？

**我的回答：** 靠抢占式调度、优先级和 SysTick 保证高优先级任务能及时抢占 比裸机循环响应更确定 但栈、锁和调度也有开销 优先级和临界区设计不好一样会卡




#### 13.5.4

> 为了控制任务周期我们需要使用延迟函数，但 `osDelay`、`vTaskDelay` 和 `vTaskDelayUntil` 有什么区别？

**我的回答：** osDelay 和 vTaskDelay 都是从调用时开始相对延时 任务执行时间会累积漂移 vTaskDelayUntil 是等到指定的绝对时间 更适合固定周期 我周期任务用的是 osDelayUntil




#### 13.5.5

> 多个任务同时访问一份数据或一个外设时，可能会产生什么问题？你打算怎样处理？

**我的回答：** 多个任务同时写一份数据 可能出现读到一半被改掉、数据撕裂或丢失更新 多个任务用同一个外设会出现命令交叉 我现在遥控快照和 MotorTask 状态用临界区整体拷贝 事件走队列 打印用 mutex




#### 13.5.6

> 中断和任务之间如何传递信息？为什么不应该在中断里直接进行复杂的数据处理？

**我的回答：** 中断只做置标志、入队、发信号量或 task notification 复杂解析放任务里 中断时间太长会影响其他中断和调度 也容易和任务同时改数据




### 13.6 电机（6.1）

#### 13.6.1

> 对于你当前的设计，若我们购入了一个新的电机，你能否在较短时间内修改驱动使其支持新的电机？

**我的回答：** 现在电机是 motor_t 加 ops 表 新电机写一个驱动 把解析、组帧和电流换算放进 ops 再在 app 里注册对象 CAN 任务不用改 只要协议资料齐 改一个驱动应该比较快 而且实验室大多都是电流驱动 比较方便




#### 13.6.2

> 我们是如何通过和电机的 CAN 通讯控制电机的？通讯过程中包含了哪些信息？

**我的回答：** 通过 CAN 发控制帧 比如 GM6020 控制帧 ID 是 0x1FE 和 0x2FE 8 个字节里每个电机 2 个字节电流 反馈里有角度、转速、电流和温度 反馈 ID 是 0x204 加电机 ID




#### 13.6.3

> 不同电机所提供的位置、速度和力矩等数据，其单位和含义是否一致？

**我的回答：** 不一致 角度可能是编码器计数或度 速度有 rpm 或 rad/s 力矩有电流码、百分比或 N·m GM6020 原始角度是 0~8191 我统一换成度 电流化到-+1 速度用 rpm 温度用摄氏度




#### 13.6.4

> 如果电机一段时间没有返回反馈数据，你的驱动应该怎样表现？

**我的回答：** 驱动本身不伪造反馈 没匹配到就返回 0 不更新时间戳 上层用 100ms 新鲜度判断 超时就认为电机离线 安全状态进 FAULT 电流清零




### 13.7 遥控器（6.2）

#### 13.7.1

> 当遥控器突然断联的时候（你可以使用手动关闭遥控器的方式来模拟这一状态），我们期望的结果是什么？

**我的回答：** 期望进入安全状态 不能继续按上一帧的摇杆值跑 现在 RemoteTask 200ms 收不到有效帧就把 online 清掉 app_cmd 的 alive 也变 false app_safety 收到后进 FAULT 电流输出 0




#### 13.7.2

> 遥控器的原始数据长什么样？我们是否需要将其处理后再发给上层应用？若要处理，又要如何处理？

**我的回答：** DR16 的 DBUS 原始帧是 18 字节 里面是四个 11bit 通道和两个拨杆状态 需要先检查长度、通道范围和拨杆值 解成 Remote_t 后 app_cmd 再把通道归一化并映射成转速或角度




#### 13.7.3

> 只要收到了固定长度的数据，是否就代表收到了一帧合法数据？

**我的回答：** 不一定 长度对了也可能是乱码或失联帧 还要看通道值、拨杆值 必要的话加帧头或校验 我现在 Remote_Decode 会检查长度、通道范围和拨杆值 通道越界就丢掉




#### 13.7.4

> 如果遥控器断联，我们还能继续沿用上一帧的控制指令吗？

**我的回答：** 不能沿用 上一帧只是历史命令 断联后继续用可能让电机一直按旧目标转 现在断联后 alive 变 false 进入 FAULT 输出清零 恢复要重新使能




### 13.8 PID 控制（6.3）

#### 13.8.1

> PID 的计算周期会影响最终结果吗？如果实际调用时间不固定怎么办？

**我的回答：** 会影响 dt 变了积分和微分结果也变 调用间隔不稳定时同一个参数效果会变 我现在每个周期用实际 tick 算 dt 并做限幅 周期任务用 osDelayUntil 固定 10ms




#### 13.8.2

> 积分项会带来什么问题？输出被限制后，积分项还应该一直累加吗？

**我的回答：** 积分项会因为长时间误差一直累加 输出饱和后继续积分会退饱和变慢甚至超调 所以输出已经限幅且误差还在同方向时不应该继续积分 我的 PID 会停止积分并对积分和输出都限幅




#### 13.8.3

> 如何判断你的闭环控制效果是好还是坏？除了“电机确实转了”，还能观察哪些指标？

**我的回答：** 不能只看电机转没转 还要看稳态误差、上升时间、超调、调节时间和有没有振荡 遥测里看 target_rpm 和 rpm、target_angle 和 actual_angle、target_current 这些曲线 后面用阶跃测试来整定




### 13.9 姿态解算（6.4）

#### 13.9.1

> 为什么会有零漂？如何减小零漂？如何评估你姿态解算这一部分的性能？

**我的回答：** 零漂主要是陀螺仪零偏、噪声、温度变化和积分误差积累 可以静止时标定零偏、加滤波、调 Mahony 参数 有磁力计的话还能帮忙 评估就看静止一段时间漂多少、转已知角度后的误差和重复性




#### 13.9.2

> 我们是否还有提升空间？BMI088 里的陀螺仪和加速度计是硬同步的吗？这会带来什么问题？

**我的回答：** 有提升空间 比如零偏标定、传感器同步和滤波 BMI088 的陀螺仪和加速度计不是硬同步的 两颗传感器读出来有时间差 这个时间差会进姿态解算 所以 dt 和读取顺序要处理好




### 13.10 应用（6.5）

#### 13.10.1

> 当我们把底层模块组合起来时，是否发现某些接口根本不好用？如果是，你打算如何修改？

**我的回答：** 现在最不顺手的是电机对象和初始化还写在 app_tasks 里 MotorTask 还直接用了 register_gm6020.h 的 AngleDiffDeg电机列表和安全输入也都按一台电机写 以后想把角度工具和电机注册抽出去 让MotorTask只认motor_t和app_safety




#### 13.10.2

> 哪些功能属于电机驱动，哪些功能属于控制算法，又有哪些功能只应该出现在当前应用中？

**我的回答：** 电机帧解析、组帧、电流和反馈换算是电机驱动 Component 里的 PID、Mahony 是控制算法 遥控到目标值的映射在 app_cmd 安全状态和输出许可在 app_safety 速度位置示例和任务编排放在 MotorTask 这种应用层




#### 13.10.3

> 如果后面换一个型号的电机，或者把遥控器换成上位机指令，你需要修改哪些地方？

**我的回答：** 换电机主要是新增驱动 改 app 里的电机对象和初始化 CAN 任务不用动 控制模式如果还是电流控制 MotorTask 基本不用改 遥控换上位机就新增一个输入源 把它输出转成 app_cmd_t 再替换遥控那一层




#### 13.10.4

> 当程序出现故障时，怎样让其他人更容易判断问题究竟发生在哪一层？

**我的回答：** 先看遥测里的 state、fault、motor_online、remote_control、imu_ok 能大致判断是安全、遥控、电机还是 IMU 再结合初始化的返回值和TEST_LOG看 BSP/CAN有没有起来 最后才看 PID 参数




---

## 14. 我对框架以后的想法

### 14.1 我最想继续完善的功能

**我的想法：** 最想补的是多电机 现在驱动层 motor_t 和 ops 已经能分发 但应用层还只挂了 motor1 MotorTask 和 app_safety 也还是单电机逻辑 想把电机列表、初始化、在线检查和 required/optional 做出来 再接第二台电机就不用到处改




### 14.2 我觉得现在设计还不够好的地方

**我的想法：** 现在电机列表和初始化还是写在app_tasks里MotorTask 也还依赖 GM6020的协议头 只有一条 CAN总线不同型号的反馈ID还会重叠 模式逻辑也没有独立主机单测 这些以后都是要动的




### 14.3 下一步准备怎么改

**我的想法：** 下一步先把电机注册和角度工具抽出来 补多电机在线/过温聚合 再给 MotorTask 的模式逻辑补纯函数测试 之后再看多总线和更多扩展 每步都先保证原来的单电机和上板功能不坏




### 14.4 如果以后继续做机器人项目，我希望这个框架变成什么样

**我的想法：** 希望以后换机器人时只写自己的电机驱动和运动任务 CAN、遥控、安全、调试这些还能直接复用 框架保持 C语言和轻量 别为了通用越写越重
当然 在询问了学长之后了解到c++的class 对于多电机控制有很大帮助 学习之后可以尝试改进




### 14.5 其他想记录的话

**我的想法：** 这次做完最大的感受是接口好不好用要自己真正接一遍才知道 比如单电机改多电机时才发现大多数结构写死了 还有测试要早点补 不然最后只靠上板看 后面加功能我会先写一个最小使用例子再封装




---

## 15. 代码约定与调试记录

- 协议、算法和状态机组件优先写成可主机测试的纯 C；
- ISR 只做时间敏感的最小工作，不在中断里打印、等待或做复杂策略；
- 共享状态用快照/临界区，事件用队列；
- 周期任务优先使用绝对延时，避免周期漂移；
- 故障路径先保证输出为 0；
- 改动关键逻辑后同步更新 README、测试和 `TEST_LOG.md`；
- 详细调试过程、上板现象和修复记录见 [`TEST_LOG.md`](TEST_LOG.md)。

