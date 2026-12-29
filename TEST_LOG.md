## 2026-11-05 USART1 echo (polling) 
- 方式：宿主机编译+审查+上板实验
- 配置：PA9(TX)/PA10(RX)，115200 8N1
- 结果：构建绿 FLASH 25048B；回声逻辑已上板验证
- 欠账：上板环回、ORE burst 实验、配对文件开关决策（Ch3 再定）
- 证据：115200波特率下能跑约230个字节 RDR容纳一个字节
## 2026-11-05 Button (EXTI)
- 方式：宿主机编译+审查+上板实验
- 配置：EXTI 下降沿 + NVIC(EXTI15_10)
- 结果：构建绿 FLASH  25328B；按键逻辑已定
- 欠账：(消抖阻塞期回声 ORE、无超时等待循环故障模式，无上板验证)销毁 换成EXTI中断
- 证据：阈值理由：按下时 到最后几毫秒才是真正起作用的沿，设定100ms足够完成沿的判断 
- 合并语义：按下两次loop只会消费一次flag 第二次判定为空操作之后不再发送字符 两次并为一次 
- sub-tick：同一极短时间的两个沿会被吞掉一个 不会产生误判
## 2026-11-7 WS2812
- 方式：宿主机编译+审查+单测四向量绿（test_ws2812.c, gcc @ D:\MSYS2\ucrt64+上板实验
- 配置：PA7/SPI6/6.0MHz/CPHA
- 结果：构建绿 FLASH  28156B；颜色变化已上板验证
- 欠账：latch 2ms阻塞（115200 下≈23 字节盲窗）
- 证据：1EDGE（例程配置） 0xC0、0xF0来源于ws2812datasheet  RES 280µs（11-13将2EDGE改为1EDGE 复验确认）
## 2026-11-7 Buzzer
- 方式：宿主机编译+审查+上板实验
- 配置：PB15 TIM12_CH2 + 无源 4000Hz 
- 结果：构建绿 FLASH   28948B；已上板验证
- 证据：最大4kHz（手册）4kHz=4mHz/（999+1）2kHz=4mHz/（1999+1）
- 4kHz占空比70%（最大时是直流电 不会响） 2kHz占空比50% CRR=0时静音 触发时按键换音 无阻塞鸣响
- 说明：PSC固定 换音调只改ARR
## 2026-11-10 Checking
- 回声：上板通过：hello 环回正确；发123回123
- 按键：上板通过：按一次就响一下 两种音调换着响
- WS2812：上板通过：红绿蓝橙轮转顺序正确、无红绿互换
- 蜂鸣器：上板通过：4k/2k双音调分辨、200ms自停
## 2026-11-8 App层构建
- 操作：将ws2812_encode.h/.c移入App test_ws2812.c放入App\test
- 方式：cd D:\firsttry\projectneo
 gcc -Wall -Wextra App/ws2812_encode.c App/test_ws2812.c -o test_ws2812.exe
.\test_ws2812.exe 宿主机构建
## 2026-11-12 Ch3
- App/ 分离：152fa21；status 无 App/、构建绿、单测重跑绿
- 再生成演练：e9eabd7；生成区四文件/App 零行/构建绿 28948B
- PA5 速度档：52b0adf（6MHz 边沿质量）
- 教训：盲 reset 事故一次——指针/磁盘/远程三地方模型入册；CubeMX 只碰干净树
## 2026-11-14 bsp_led and bsp_buzzer
- 前瞻：两者均放入BSP层 bsp_led入LED/ bsp_buzzer入BUZZER/
- 结果：构建绿 已commit+push main.c得到瘦身效果 bsp函数可以直接调用
- 备注：初始化状态绿灯闪两次和 循环状态蓝/青 250ms/250ms切换着亮（11-24由于rtos蓝灯亮灭过程有噪音加入青色） 由于暂无error 红色指示灯不编入
- 欠账：ERROR 态未实现（无可观测故障源）
## 2026-11-16 bsp_uart (1)
- 前瞻：bsp_uart已放入BSP/UART（bsp_uart_init未开始写 第 3 级开中断接收时再填）
- 细节:Send函数封装HAL_UART_Transmit,其不同放回值有不同颜色反馈（-1/-2 两个分支还没验证）
- 方式和操作：绿灯闪两下后转蓝灯常亮，按键时蜂鸣器响，VOFA发123收123 发321收321
- 结果和证据：上板，VOFA 115200，按键后收到 D，灯变成 (230,145,56)，过了300ms回到蓝色灯（代码300ms）
- 故障纠正：Send函数返回值改变的颜色代码中的color_tick 用了 uint8_t 保存 HAL_GetTick() 的返回值 被截断 计时错误
- 教训：用来保存 HAL_GetTick() 返回值的变量必须和它的返回类型 uint32_t（Tab键补全一定要二次检查）
- 欠账：-1/-2 分支没有在板上验证 回声仍然直接调 HAL（留到第 3 级）
- send超时固定100ms length>1152必超时（推导：10 bit/字节，86.8 µs/字节）待决 
## 2026-11-17 bsp_uart (2)
- 方式：上板、VOFA 115200，printf 打印 boot ok、count=%d、pi=%f
- 结果：boot ok、count=123 正常；加选项前 pi= 为空，加选项后 pi=3.140000
- 证据：nano.specs 所在行；FLASH 38544 → 46388 B
- 教训：__io_putchar少打了字母 这个错没有任何报错 是 syscalls.c里的弱声明挡住了 
- -u _printf_float 一开始放进了 target_link_directories 放错命令不报错 只是不生效
- 前一次 Flash 增量不能当证据 因为同时改了代码
- 欠账：send 的超时固定100 ms length > 1152超时 printf逐字符调send函数 不能在中断里用 -1/-2 分支没验证 上一次的两个乱码字节来源不明
## 2026-11-19 bsp_uart (3) 环缓冲
- 方式：上板VOFA115200+宿主机 printf 验证
- 配置：RX环缓冲SIZE=128/MASK=12 字节满后丢弃新的保留旧的
- 只有中断改动head 循环改动tail
- 中断回调结束再调用一次Receive_IT 不调用只能收一个字节
- 结果：hello/123 回声正常；400个字节连发全部返回
- 证据：VOFA 截图；发10个字节一个没丢 发51个字节丢1个 大概在35位  90个字节丢2个 大概在36位左右
- 因为send函数和getc函数每跑一圈就加一点误差 达到阈值就会丢
- 环缓冲后 400 全回
- 欠账：接收TX依然阻塞（IT/DMA 待遥测上量）；在ch6用DBUS时再组装成帧格式；receive() 阻塞版留调试口；
  -1/-2 分支未上板；printf不可用于中断；send超时100ms对应1152字节上限
## 2026-11-21 bsp_imu 
- 方式：上板VOFA115200，手动移动喵板观察六轴的值
- 操作：从机id识别和认证 datasheet（0x1E/0x0F）
- 证据：ACC_CONF=0xA8（bit7必须置1、ODR是低4位、BWP是高4位；datasheet第八页的0xA是高半字节）
- 结果：acc与gyro都能够正常启用 并且可以读出六轴的原始值
- 问题：acc需要使能两次 第一次容易被忽略 不然acc3轴值无法读出
- 欠账：温度未读、DRDY/EXTI、DMA、gyro 零偏标定（Ch6再做）
## 2026-11-22 bsp_can (限Internal loopback测试中)
- 方式：上板Internal LoopBack 模式 依旧VOFA115200
- 配置：FDCAN1 PD0/PD1，Classic帧，1Mbps（HSE24M/ presc1/TS1=17/TS2=6 采样点75%左右）
  RxFifo0=3/TxFifoQueue=3 元素，StdFilters=0 + 全局接受，NVIC IT0
- 结果：回环通过——每秒 TX id=0x123 [cnt,0xAA]，中断收到并打印d0递增
- 证据：VOFA连续RX行；psr LEC=0、ecr=0
- 教训1：TxFifoQueueElmtsNbr或者RxFifo0ElmtsNbr=0导致无邮箱或者无接收槽，接收帧的时候就会失败
- 教训2：ConfigGlobalFilter必须在HAL_FDCAN_Start 之前调用
- 教训3：本版HAL的DataLength=字节数（不是len<<16）之前写错导致 DLCtoBytes[] 越界
  消息RAM越界写导致HardFault（GDB定位在FDCAN_CopyMessageToRAM）
- 欠账：上CAN总线（使用Normal mode+AutoRetransmission Enable+第二节点+两个120Ω电阻抗干扰）；
  扩展帧、硬件过滤器、Bus-Off恢复策略
## 2026-11-24 Ch5 FreeRTOS
- 方式：上板 VOFA115200 uart1 SPI2 SPI6 CAN四种通信方式可以同时进行（伪同时）
- 配置：接口使用CMSIS-RTOSV2 tick 1000Hz，heap 32KB；4个任务（T1 20ms、task2 200ms、
  LED 500ms、IMU 100ms）；T1/LED/IMU 优先级 Above Normal/Normal/AboveNormal
- 结果：周期准确（200/100ms零漂移） 四路输出无插入 发送丢失LOST=0 IMU a[z]大约为1000mg
- 证据：VOFA截图+灯闪视频
- 教训1：osDelay 相对延时误差累计（201/202ms）所以控制周期用osDelayUntil
- 教训2：高优先级任务会抢占低优先级任务的HAL_UART_Transmit导致HAL_BUSY整行丢失（实测LOST递增到50+）
- 教训3：osMutexNew在osKernelInitialize之前调导致BASEPRI常置导致SysTick 被屏蔽
- 教训4：printf逐字符send，mutex只保护到单字节 导致行内插入；改 bsp_uart_printf 整行发送
- 教训5 ：状态码0=成功，if(funcation()) 方向反了导致LOST/SENT统计颠倒
- 教训6 ：osDelayUntil必须在每圈末尾 不然漏掉会导致高优先级任务空转饿死低优先级
- 教训7：WS2812实测：把"灭"改成青色后仍出现绿，证明绿与代码无关 需在上电后发一帧有效数据覆盖.同理任何“灯不受控”现象先怀疑器件上电状态再怀疑代码
- 欠账：真总线CAN、UART发送异步化、姿态解算
## 2026-11-26 GM6020 基本控制
- 配置：电流模式（已开电流环），控制帧 0x1FE(手册中的电流格式)，反馈 0x205(手中的电机ID是1(1+0x204))，传输频率1Mbps
- 结果：指令 300/800  电机稳定转动，rpm/cur/temp 反馈正常
- 实测：cmd=300 rpm；cmd=800 rpm=
- 教训：电压指令打进电流模式造成橙灯常亮（手册指示灯表可判断模式）
## 2026-11-29 BMI088 三轴解析数据
- 方式：上板VOFA
- 结果：三轴能读出值 yaw pitch roll均已进行-+30度测试
- 图片：[img.png](img.png)
## 2026-11-30 GM6020 发送数据一般化
- 方式；将GM6020的can通信独立成四个函数 对应初始化 收帧 下指令 组帧
- 结果：一帧可以控制四台电机的电流 换电机改接口即可
- 理解：一定不能将底层数据接收和某一个电机绑定 设置独立接口
## 2026-12-5 遥控器接口设置
- 方式：将uart remote部分进行了调整 用FreeRtos给予的taskENTER()和taskEXIT()关闭Rtos控制的中断保证数据完整性
- 结果：使数据发送有基本判断 对于不符合条件的数据可以先识别在判断是否发送 uart5在VOFA窗口能够正常接收到遥控器数据的原始值和解析后的数值
- 理解：数据在局部和全局皆可设置接口 可以先在局部判断合法性再传递到全局接口保存 不污染数据
- 纠错：uart5停止位必须为1
## 2026-12-07 遥控上板与主机单测（ch6.2）
- 方式：UART5 中断接收 18 字节 → remote_rxQueue(8×18) → RemoteTask 解码 → g_remote 快照（taskENTER_CRITICAL）
- 配置：UART5 100000 8E1、NVIC 优先级 5；HAL_UART_ErrorCallback 里重挂 HAL_UART_Receive_IT；Remote_Decode 校验通道范围与拨杆
- 现象：开中断前 RAW 一行打印出 A5 A5 A5 A5 —— 那是局部变量未初始化时的 FreeRTOS 栈填充值
- 结果：18 字节帧正常进来；ch0..ch3 / sw / online 随操作变化；关遥控 200ms 内 online=0
- 证据：串口 RAW 行 + 解析行；VOFA 观察
- 教训1：手册写 UART5 停止位 2，实测必须 1（手册会错，以实测为准）
- 教训2：HAL 遇到帧/校验错误会停止 IT 接收，必须实现 ErrorCallback 并重新挂起
- 教训3：ISR 只入队，解析和超时判断都在任务里；共享快照用临界区整体拷贝
- 欠账：队列满策略；速度环阶跃验证
## 2026-12-13 遥测任务与状态机接入（ch6.5）
- 方式：删除 Ch5 演示任务 Task2，把 Task1 改名为 TelemetryTask（5Hz、低优先级、栈 256）；PIDTask 接入 app_control：Remote_GetData → App_CmdFromRemote → 填 app_fb_t → APP_Control_Step → PID → SetCurrent
- 配置：g_remote / g_app_out 用临界区快照；遥测 5Hz 输出一行
- 结果：控制任务里不再打印；遥测行显示 st/tg/rpm/cmd/fault/rc/ch2；app_control 主机测试 25 条通过
- 教训1：控制与遥测分离——控制任务只算不打印
- 教训2：状态机入口唯一（Step），先写安全默认输出，再按状态填
- 欠账：LED 状态灯语；位置模式
## 2026-12-14 文档与注释整理
- 方式：写 README 初稿与 docs/INTERVIEW_QA.md；项目注释统一中文；IMU 换算宏从 bsp_can.h 移到 bsp_imu.h；自写练习目录移出仓库并加入 .gitignore
- 结果：构建通过；当时 94 条主机测试全过
- 教训1：CubeMX 每次 Generate 都可能重置参数，队列条目大小等关键项要放 USER CODE 自建
- 教训2：测试脚本要真正传播失败（后面发现 build_test.bat 测试失败仍报 ALL PASSED）
- 理解：框架文档、模块职责表与接口约定和代码同样重要
## 2026-12-15 模式/急停/软限位与状态机单测
- 方式：s2 拨杆 1=速度 2=位置 3=急停；app_control 增加 APP_MODE_SPEED/POSITION/ESTOP、APP_FAULT_ESTOP 位、软限位 ±80°、无扰切换（进入 RUN 或切位置时 target_angle=当前角度）；app_cmd 做 s2 映射
- 结果：状态机测试 25增加到51 条；五套主机测试合计 130 条全过；固件编译通过
- 教训1：状态迁移完成后才输出状态，否则 out.state 是旧值
- 教训2：无扰捕获只能发生在“刚进入 RUN 或刚切模式”的一拍，每拍都覆盖会导致位置模式不动
- 教训3：急停既要进 FAULT 又要写 fault_reason 位；FAULT 锁存，必须 s1 重新上升沿才恢复
- 教训4：枚举类型不要混用（ac->mode 与 APP_RUN 比较）；mode_change 用 ac->mode != cmd->mode
- 教训5：build_test.bat 的 set FAILED=1 后多一个空格，比较永远失败，测试失败也会报 ALL PASSED；已修
## 2026-12-16 角度换算与位置外环（ch6.5 pos）
- 方式：GM6020_AngleToDeg（0~8191 → 0~360°）+ GM6020_AngleDiffDeg（卷绕取最短路径 ±180°）；PIDTask 改成串级：pid_position（角度 → 目标 rpm）→ pid_speed（rpm → 电流），位置误差用 pid_update(&pid_position, err, 0.0f, dt)
- 配置：pid_position 初始 kp=3 ki=0，输出限幅 ±100rpm；速度模式每拍 reset 位置环；非 RUN 两个 PID 都 reset
- 结果：GM6020 测试 24 → 34 条；总 130 条通过；固件编译通过（FLASH 86024 B）
- 教训1：单圈绝对值角度在 0/8191 处卷绕，不能直接 target-actual，要归一化到 -180~180 取最短路径
- 教训2：fb.angle_deg 之前没赋值，是栈垃圾值；上板前补 GM6020_AngleToDeg
- 教训3：串级中速度环的目标要来自位置环输出，否则位置环白算
- 教训4：printf 格式串占位符数量要和参数一致，否则后续参数全部错位（遥测曾少传一个角度）
- 欠账：上板验证角度方向与参数、LED 状态灯语、位置阶跃曲线
## 2026-12-17 位置模式上板 / 遥控排查
- 方式：上板 + VOFA，看遥测和 RXraw
- 现象：电机灯橙绿交替；mode 调不到 1；推杆没反应
- 排查：遥测 state=3 fault=0x1 remote_control=0，遥控数据丢了；加 u5rx 计数（约70帧/s）和 RXraw 打印，帧是 01 38 00 00 00 00，ch≈0、sw=0，Remote_Decode 拒收 → 判断是接收机 fail-safe
- 转折：上电时 s1 已经在使能位，IDLE 不会启动；先回非使能位再拨下才正常
- 结果：遥控恢复；LED 按状态显示（IDLE 橙慢闪 / RUN 速度青 / RUN 位置蓝 / FAULT 红闪）；电机反馈正常（id=1 angle≈3469 temp=25）
- 教训1：fail-safe 帧会被合法性校验拒绝（安全设计），不是串口 bug；先看 raw
- 教训2：上电和 FAULT 恢复都要先让 s1 回非使能位再拨下，靠新的上升沿
- 教训3：接收机绿灯亮只说明接收机工作，要看 u5rx/RXraw 才知道 MCU 收到的是不是有效帧
- 教训4：mode 只在 RUN 更新，IDLE/FAULT 下拨 s2 不变
- 教训5：taskDISABLE_INTERRUPTS() 不能配 taskEXIT_CRITICAL()，要 taskENTER_CRITICAL()/taskEXIT_CRITICAL()；配错会 configASSERT 关中断死循环
- 欠账：S1/S2 物理档位和数值对应待实测；位置模式方向/参数等电机；调试打印已撤
## 2026-12-19 代码清理
- 现状：调试打印注释掉后还有 7 个 unused 警告（can_ret / amg / gdps / 4 个 CAN 计数）
- 处理1：can_ret 改成只在 bsp_can_init() 失败时打印，保留返回值判断
- 处理2：删除 IMUTask（ATTITUDETask 已读 IMU；两个任务读 SPI2 也没互斥），同步 CubeMX 任务表和 .ioc
- 处理3：删 CANTx 的 ok/bad、CANRx 的 idle 诊断、bsp_can.c 的 ISR 调试计数和对应打印
- 结果：7 个任务；构建 0 warning（FLASH 85464B）；130 条主机测试通过
- 教训1：调试打印是临时脚手架，定位完要连同计数/变量一起删，不能只注释
- 教训2：删任务要同步 CubeMX 任务表、.ioc、main.c、README
- 补（12-18 实测）：ch0 右横 / ch1 右纵 / ch2 左横 / ch3 左纵；app_cmd 速度=ch3、位置=ch2；之前把 ch2 当油门是错的
## 2026-12-19 位置模式参考角（±80 相对偏移）
- 问题：位置模式软限位按绝对角 ±80，板子当前 152.4° 时进位置模式目标被钳成 80°，无扰失效
- 改法：app_control_t 加 angle_reference；进位置模式/切模式时记当前角度；摇杆给偏移，限 ±80 后 target_angle = angle_reference + offset
- 测试：改 test_mode_switch_bumpless / test_position_enter_run 的预期，新加 test_position_relative_ref / test_init_estop；AppControl 51→56，总 135
- 同时修：APP_INIT 改成 fault ? FAULT : IDLE（上电急停直接 FAULT）；else 分支补 out->target_angle
- 结果：构建 0 warning；135/135；README 同步（当时的 INTERVIEW_QA/PROJECT_POSITION 后来删了）
## 2026-12-20 拨杆映射纠正 / LED+蜂鸣器 / CAN 恢复 / 位置模式上板
- 问题：拨杆字段和物理左右反了：右拨杆=sw[0]（上2中3下1），左拨杆=sw[1]（上/中1下0）；CAN 红黑接反没反馈；蜂鸣器在 FAULT 里 while(1) 重触发把任务卡死
- 排查：串口打 b5/sw0/sw1 得拨杆表；打 ch0~ch3 发现 ch2 右半侧最大只有 1172（其他轴约1600）
- 改法：remote.c 允许 sw[1]=0 并补测试；app_cmd enable=sw[1]==1，mode 用 sw[0]（上速度/中位置/下急停）；位置角改用 ch3（ch2 待修）
- LED_BUZZER：10ms 基准；INIT 黄闪 / IDLE 橙 / RUN 速度青 / RUN 位置紫 / FAULT 红闪；按键短鸣；FAULT 每秒一声
- CANRxTask / TelemetryTask 栈 512 words；速度环 kp=6 ki=0.1 kd=0.1
- 结果：state=2 fault=0x0；模式切换、位置模式无扰进入正常；位置角可用 ch3 控制
- 欠账：ch2 右半行程异常（遥控器硬件）；位置环参数/阶跃数据；新速度环参数待再验证；调试打印已撤
## 2026-12-21 主机单测补全（app_cmd + WS2812）
- 问题：拨杆映射写错到上板才发现，app_cmd 之前没单测；test_ws2812.c 的 include 还是旧目录，也没进 build_test.bat
- 改动：新增 test_app_cmd.c（32 条）；修 test_ws2812.c（include、计数、G/R/B 位序和首尾位，9 条）；接入 build_test.bat
- 结果：7 套 178 条全过（14+11+34+22+9+32+56）
- 欠账：app_cmd 映射按现在这支遥控写死，换遥控或修 ch2 后测试要同步改
## 2026-12-21 README 框架说明
- 方式：README 改成给使用者看的，补快速开始、安全操作、遥测、分层、模块职责、数据流/并发、状态机、遥控映射、控制算法、扩展指南、测试/上板验证和已知限制
- 结果：构建 0 warning；主机 178/178；内容跟当时的 LED RGB、拨杆映射对得上
- 欠账：架构图还是文本；代码或映射改了要同步 README
## 2026-12-22 遥控原始值 / CMake / 注释精简
- 方式：主机测试 + 构建；对照实验室 dr16 看了下遥控原始值
- 遥控：Remote_t.ch 改 uint16_t（4通道）；
- 框架：组件和 app_control 加 CMakeLists，导出 projectneo::xxx；TEST 用 CMake/CTest；README 补说明；main.c/main.h 移到 Application/main；固件根 CMake 和 build_test.bat 没动
- 注释：头文件大段 API 说明撤回，恢复短注释；必要注释改成我的短句风格；顺手修了 app_control 两处写反的 state_time 注释；测试注释也压了
- 验证：ctest 7/7；build_test.bat 178/178；固件 0 warning（FLASH 85896B）
- 欠账：固件根 CMake 还没链组件 target；app_cmd 映射按当前遥控写死
## 2026-12-26 无电机核对 / 遥测补 motor_online
- 方式：对照考核要求查代码；固件构建 + 主机测试
- 改动：TelemetryTask 增加 motor_online（100ms 内有没有 0x205 反馈）；README 同步遥测字段、补考核要求对照和速度环验证步骤
- 核对：速度模式链路（ch3 → target_rpm → app_control → pid_speed → GM6020 → 0x1FE）代码完整；缺的是电机实机验证；使能、失联、急停、LED、串口逻辑都有
- 结果：固件 0 warning（FLASH 85944B）；CTest 7/7；build_test.bat 178/178
- 欠账：电机到位后做速度环 ±50/±100 rpm 阶跃、断联和反馈超时实机复测
## 2026-12-29 框架调整 / 职责细分
- 方式：固件干净构建 + 主机单测 + 只接板子；没有电机和遥控接收机
- 电机：CANTx/CANRx 走 motor_tx_all / motor_rx_all，PID 输出换算成标幺电流；PIDTask 改名 MotorTask；新增 motor 主机测试 31 条
- 安全：app_control 的故障检测、使能上升沿、FAULT 锁存抽到 app_safety；app_control 只留速度/位置示例；新增 app_safety 测试 25 条，原 app_control 56 条保留
- 底层：BSP 只留 SPI、CAN、UART、PWM、GPIO、TIME；BMI088、LED、蜂鸣器、遥控接收移到 Module；删掉旧 BSP/IMU、BSP/LED、BSP/BUZZER
- 修 BMI088：软复位后先 dummy read，再写 PWR_CTRL=0x04、PWR_CONF=0x00；之前先写 PWR_CONF 导致 acc 一直 suspend
- 上板：acc id 0x1E、gyro id 0x0F，量程和寄存器都正常，acc 和 gyro 数据随板子姿态变化；LED、蜂鸣器行为与拆分前一致；没有遥控和电机时 state=3、fault=0x3 正常
- 结果：固件 0 warning（FLASH 87800B）；CTest 9/9；build_test.bat 234/234
- 教训：BSP 只管总线，具体器件放 Module；BMI088 软复位后不能直接写配置；模块搬完要确认原来的输出行为不变
- 欠账：UART/Remote 中断接收和速度环还没有实物验证；README 还没按新结构同步
## 2026-12-29 应用层收口 / MotorTask
- 方式：固件干净构建 + 主机单测；没有电机和遥控接收机
- 结构：删除 app_control；速度/位置双模式和 PID 搬进 MotorTask；app_task 只留 MotorTask 和其余服务任务；app_cmd 独立到 Application/app_cmd；公共类型移到 app_types.h
- 安全：APP_Safety_Step 只由 MotorTask 每轮开头调用；非 RUN 时电流清零并复位 PID；LED 和遥测改读 MotorTask_GetStatus 快照
- 测试：app_control 的 56 条集成测试随模块删除；保留 app_safety 25 条、app_cmd 32 条等
- 结果：固件 0 warning（FLASH 88112B）；CTest 8/8；build_test.bat 178/178
- 上板：接上电机后能正常转动，功能与改动前一致；无遥控/无电机时仍按预期进入 FAULT
- 欠账：双模式运动的主机测试暂缺；README 还没同步
