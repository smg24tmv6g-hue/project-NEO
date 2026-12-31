# projectneo —— STM32H723 + FreeRTOS 电控框架

RoboMaster 电控二阶段项目，一个分层、可测试、可扩展的 C 语言嵌入式控制框架。

- 主控：STM32H723VGT6，Cortex-M7，FreeRTOS（CMSIS-RTOS2，tick 1 kHz，heap 32 KB）
- 工具链：STM32CubeMX + CMake + arm-none-eabi-gcc + OpenOCD/ST-Link
- 当前应用：遥控器控制一台 GM6020，单速度模式闭环，统一安全状态机
- 主机测试：8 个测试程序，161 条断言
- 分层：Core / BSP / Module / Component / Application

> 思考题回答和对框架以后的想法见 [ANSWERS.md](ANSWERS.md)；调试过程见 [TEST_LOG.md](TEST_LOG.md)。

---

## 1. 快速开始

### 1.1 环境

- 开发板：达妙 DM-MC02，主控 STM32H723VGT6
- CMake ≥ 3.22、Ninja、arm-none-eabi-gcc
- 烧录：OpenOCD + ST-Link
- 主机测试：CMake + GCC
- STM32CubeMX 只在修改 `.ioc` 或外设配置时需要

确保下面工具能在 `PATH` 中找到；使用 STM32CubeCLT 时，把其 CMake、Ninja 和 GNU-tools-for-STM32 目录加入当前终端环境，或在 CLion 工具链设置中指定：

```text
cmake
ninja
arm-none-eabi-gcc
openocd（烧录时）
gcc（主机测试时）
```

构建配置使用相对路径，不依赖作者电脑上的项目目录。

### 1.2 编译和烧录

```powershell
git clone https://github.com/smg24tmv6g-hue/project-NEO.git
cd project-NEO

cmake --preset Debug
cmake --build --preset Debug
```

固件输出：

```text
build/Debug/projectneo.elf
```

烧录（在仓库根目录执行；连接 ST-Link，板子接 USB-C 供电）：

```powershell
openocd -f tools/openocd/stm32h723.cfg `
  -c "program build/Debug/projectneo.elf verify reset exit"
```

当前 OpenOCD 配置针对 ST-Link；换 DAP-Link 时需要修改接口配置。

### 1.3 主机测试

```powershell
cmake -S TEST -B TEST/build -G Ninja -DCMAKE_C_COMPILER=gcc
cmake --build TEST/build
ctest --test-dir TEST/build --output-on-failure
```

Windows 上 `gcc` 已在 `PATH` 时，也可以直接运行 `build_test.bat`。

当前 CTest 显示 `8/8`，表示 8 个测试程序；各程序内部合计 161 条断言，见第 6 节。

### 1.4 上电与操作

| 物理开关 | 位置 | 作用 |
|---|---|---|
| 右拨杆 S1 | 上（2）/ 中（3） | 速度并使能 |
| 右拨杆 S1 | 下（1） | 停止 / 关闭使能 |
| 右拨杆 S1 | 0 | 非法值，按急停处理 |
| 左拨杆 S2 | — | 不使用 |

推荐流程：

1. 上电前把 S1 放在下（停止）
2. 串口 115200 查看遥测，应进入 `IDLE`
3. 把 S1 拨到上或中，进入 `RUN`
4. 左摇杆 ch3 控制目标转速，满杆约 ±400 rpm
5. S1 拨回下则停止；故障锁存后需先把 S1 拨回下，再重新拨到上或中

状态灯：

```text
INIT  黄色闪烁
IDLE  橙色常亮
RUN   蓝色常亮
FAULT 红/绿交替闪烁，蜂鸣器每秒响一次
```

遥测（USART1，115200 8N1，5 Hz）示例：

```text
state=2 target_rpm=0 actual_angle=117.4 rpm=0 target_current=0 motor_online=1 fault=0x0 remote_control=1 mode=0
```

主要字段：

| 字段 | 含义 |
|---|---|
| `state` | 0=INIT，1=IDLE，2=RUN，3=FAULT |
| `mode` | 0=速度，1=急停 |
| `target_rpm` / `rpm` | 目标转速 / 实际转速 |
| `actual_angle` | GM6020 反馈角度 |
| `target_current` | 下发电流码，±16384 对应 ±3 A |
| `fault` | 0x1 遥控失联，0x2 电机丢失，0x4 过温，0x8 急停 |
| `remote_control` / `motor_online` | 遥控、电机反馈是否有效 |
| `imu_ok` / `roll,pitch,yaw` | IMU 是否有效和姿态角 |

---

## 2. 项目结构与分层

![projectneo 分层结构](docs/framework_architecture.png)

- `BSP`：只封装外设事务，不理解电机协议、遥控协议或安全策略
- `Module`：组合 BSP 和算法，提供设备级服务，例如 IMU、LED、蜂鸣器和遥控接收
- `Component`：纯逻辑组件，不依赖 HAL 和 RTOS，可在 PC 上测试
- `Application`：启动、任务调度、安全判断和控制策略
- `Component/MOTOR`：用结构体和函数指针表实现电机对象的多态

---

## 3. 启动、任务和控制链

### 3.1 启动顺序

```text
CubeMX 外设初始化
  -> app_init_hw()        UART / 蜂鸣器 / LED / IMU / 电机初始化
  -> CubeMX 创建 remote_rxQueue
  -> app_init_rtos()      UART 互斥量 / CAN 队列 / CAN 初始化 / 遥控接收启动
  -> 创建 RTOS 任务
  -> osKernelStart()
```

`app_init_hw()` 在队列和任务创建前执行，`app_init_rtos()` 依赖已经创建的 `remote_rxQueue`，因此分成两个函数。

### 3.2 任务表

| 任务 | 优先级 | 周期/触发 | 职责 |
|---|---|---|---|
| `LED_BUZZERTask` | Normal | 10 ms | 灯语、蜂鸣器 |
| `MotorTask` | AboveNormal | 10 ms | 安全判断、速度 PID、电流下发 |
| `CANTxTask` | AboveNormal | 1 ms | `motor_tx_all()` 发送控制帧 |
| `CANRxTask` | High | `can_rxQueue` | `motor_rx_all()` 解析反馈 |
| `ATTITUDETask` | AboveNormal | 5 ms | `IMU_Update()` |
| `RemoteTask` | High | `remote_rxQueue` | DBUS 解码、维护遥控快照 |
| `TelemetryTask` | Low | 200 ms | 5 Hz 串口遥测 |

### 3.3 控制链

```text
遥控器
  -> UART5 / remote_rxQueue
  -> Remote_Decode
  -> App_CmdFromRemote
  -> APP_Safety_Step
  -> 速度 PID
  -> motor_set_current
  -> CANTxTask / motor_tx_all
```

电机反馈：

```text
GM6020 反馈
  -> FDCAN RxFIFO0 中断
  -> can_rxQueue
  -> CANRxTask
  -> motor_rx_all
  -> 更新 feedback / online / last_rx_tick
```

当前保留“中断入队、任务解析”的方式：中断只入队，CAN 帧解析在 `CANRxTask` 中完成。

### 3.4 安全状态

状态：`APP_INIT -> APP_IDLE -> APP_RUN / APP_FAULT`

| 故障位 | 含义 |
|---|---|
| 0x1 | 指令源失联 |
| 0x2 | 电机反馈丢失 |
| 0x4 | 电机过温 |
| 0x8 | 急停 |

- 只有 `APP_RUN` 才允许输出；非 RUN 时电流清零并复位 PID
- 使能使用上升沿，上电时如果已经使能不会自动启动
- FAULT 会锁存，故障消失后需要重新制造使能上升沿
- 当前只有 `MotorTask` 调用 `APP_Safety_Step()`

---

## 4. 关键接口

### 4.1 电机

`motor_t` 是公共对象，`motor_operations_t` 是 C 语言的函数指针表：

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
int motor_tx_all(motor_t *const motors[],uint8_t count,motor_send_fn send,void *ctx);
int motor_rx_all(motor_t *const motors[],uint8_t count,uint32_t can_id,
                 const uint8_t *data,uint8_t len,uint32_t now_tick);
```

- 电流归一化到 `[-1,1]`
- `motor_tx_all()` 按 `ops` 分组发送
- `motor_rx_all()` 逐个调用电机的 `on_can_rx()`，命中后由通用层更新在线时间戳
- 当前应用只配置一台 GM6020，通过 `App_GetMotor(0)` 获取

### 4.2 应用层入口

```c
void app_init_hw(void);
void app_init_rtos(void);

void App_MotorInit(void);
uint8_t App_GetMotorCount(void);
motor_t *App_GetMotor(uint8_t index);
bool Remote_GetData(Remote_t *out);
```

`App_CmdFromRemote()` 把遥控器数据转换成 `app_cmd_t`。

### 4.3 IMU 和算法

```c
int IMU_Init(void);
int IMU_Update(float dt);
bool IMU_GetData(imu_data_t *out);
```

`imu_data_t` 包含 `roll/pitch/yaw_deg`、`acc_mg[3]`、`gyro_dps[3]`、`update_ms`、`valid`；`IMU_GetData()` 使用临界区复制快照。

```c
void pid_init(pid_ctrl_t *p,float kp,float ki,float kd,
              float out_min,float out_max,float i_min,float i_max);
float pid_update(pid_ctrl_t *p,float target,float feedback,float dt);
void pid_reset(pid_ctrl_t *p);
```

PID 和 Mahony 都是独立的纯算法组件。

---

## 5. 遥控、速度环和扩展

### 5.1 当前映射

| 摇杆/开关 | 通道/值 | 用途 |
|---|---|---|
| 右摇杆左右 | ch0 | 当前未使用 |
| 右摇杆上下 | ch1 | 当前未使用 |
| 左摇杆左右 | ch2 | 当前未使用 |
| 左摇杆上下 | ch3 | 目标转速 |
| 右拨杆 S1 | 2/3 | 速度并使能 |
| 右拨杆 S1 | 1 | 停止 |
| 右拨杆 S1 | 0 | 急停 |

速度目标：`Remote_Normalize(ch3) * APP_MAX_RPM`，当前 `APP_MAX_RPM=400`。

这台遥控器的 ch2 右半侧行程只有约 1172；左拨杆 S2 只有 0/1 两个值，与标准 DR16 三档不同。当前代码不使用 S2，只保留 S1。

### 5.2 速度环

```c
pid_init(&pid_speed,6.0f,0.1f,0.1f,-2000.0f,2000.0f,-2000.0f,2000.0f);
```

- 周期 10 ms，`dt` 使用实际调度时间并限幅
- 输出限幅 ±2000，积分限幅 ±2000
- 当前只有速度模式，位置模式和位置 PID 已删除

### 5.3 电机扩展

当前电机对象都在 `Component/MOTOR`：

- 公共接口：`Motor/motor.c/.h`
- GM6020 适配层：`Divers/GM6020/motor_gm6020.c/.h`
- GM6020 原始协议：`Divers/GM6020/register_gm6020.c/.h`

加同型号电机：

1. 增加电机对象并加入 `motor_list`
2. 在 `App_MotorInit()` 中初始化其 ID
3. CAN 任务已使用 `App_GetMotorCount()`
4. 在 `MotorTask` 中决定它是否参与控制
5. 如果是必需电机，更新安全输入

加新型号电机：

1. 新建 `Component/MOTOR/Divers/<型号>/` 驱动
2. 结构体第一个成员必须是 `motor_t base`
3. 实现 `set_current`、`on_can_rx`、`tx_group`
4. 把源文件加入 `Component/MOTOR/CMakeLists.txt`
5. 在应用层创建、初始化并加入 `motor_list`

注意：当前只有一条 CAN 总线；GM6020 和 M3508 的反馈 ID 存在重叠，混装前需要解决总线或 ID 问题。目录 `Divers` 的拼写后续可统一改为 `Drivers`。

---

## 6. 测试与已知边界

| 测试 | 文件 | 断言数 |
|---|---|---|
| PID | `TEST/test_pid.c` | 14 |
| Mahony | `TEST/test_mahony.c` | 11 |
| GM6020 协议 | `TEST/test_gm6020.c` | 28 |
| 电机统一接口 | `TEST/test_motor.c` | 34 |
| 遥控解码 | `TEST/test_remote.c` | 18 |
| WS2812 编码 | `TEST/test_ws2812.c` | 9 |
| 安全状态机 | `TEST/test_app_safety.c` | 25 |
| 遥控指令映射 | `TEST/test_app_cmd.c` | 22 |
| **合计** | | **161** |

已知限制：

- 当前应用只控制一台 GM6020，`MotorTask` 和 `app_safety` 还没有多电机聚合逻辑
- 当前只有一条 CAN 总线，没有多总线实例参数
- 没有看门狗等功能
- 速度控制逻辑没有独立主机单测，主要靠 `app_safety`、`app_cmd`、电机协议测试和上板验证
- 速度环阶跃、超调、静差数据仍需测试和整定
- `Application` 不再直接访问 HAL；时间使用 `bsp_time_ms()`，CAN 错误码使用 `bsp_can_get_error()`
- `Application` 和 `Module/IMU` 仍直接使用 CMSIS-RTOS/FreeRTOS 接口
- PA15 按键 EXTI 回调已删除；CubeMX 中残留的 PA15 EXTI 配置不影响当前功能

---

## 7. 参考资料与约定

### 7.1 第三方和参考资料

- STM32CubeMX 生成的 HAL、CMSIS-RTOS2、FreeRTOS 和启动代码：STM32CubeMX / ST 官方软件包，许可文件保留在 `Drivers/` 和 `Middlewares/`
- GM6020 协议：DJI RoboMaster 官方手册
- DR16/DBUS 协议：RoboMaster 遥控器资料中的解析说明及本机实测
- FDCAN 配置：ST STM32H723 手册和网络资料
- BMI088 初始化和寄存器配置：BMI088 数据手册
- Mahony 姿态解算：由于知识限制，经本人查询网络资料、了解原理后使用dsh移植/编写
- 多电机对象结构体指针思路参考：RoboMaster 社区电机库示例的 Motor_Operation/Motor_object、湖南跃鹿战队多电机指针模式、电子科技大学 LIMITI 战队的统一 Motor 框架驱动，以及实验室学长的建议
- WS2812 编码：立创商城同款型号的 0/1 码电平持续时间
- PID、统一电机接口和本项目的 BSP/Application 代码：在本项目中实现

### 7.2 代码约定

- 协议、算法和状态机优先写成可主机测试的纯 C
- ISR 只做最小时序操作，不打印、不等待、不做复杂策略
- 共享状态用快照或临界区，事件用队列
- 周期任务优先使用绝对延时
- 故障路径先保证输出为 0
- 改关键逻辑后同步更新 README、测试和 `TEST_LOG.md`

详细调试过程见 [TEST_LOG.md](TEST_LOG.md)，思考题回答和框架想法见 [ANSWERS.md](ANSWERS.md)。
