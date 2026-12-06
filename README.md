# 四轴飞行器课程工程 · FHX 分支

这里有六个独立 Keil 工程和一个集成工程，均面向 NUCLEO-F401RE。先打开要调试的工程，按下面的表接线，再在 Keil 里编译和下载。

## 从哪里开始

| 我想做什么 | 打开哪个工程 | 目前状态 |
| --- | --- | --- |
| 读取 GY-86，看看传感器数据怎么变化 | [GY86/Project.uvprojx](GY86/Project.uvprojx) | 有 Python 窗口，可看三轴加速度、角速度、磁场和 MPU6050 温度。 |
| 读遥控器的四路舵量 | [My_Receiver/Project.uvprojx](My_Receiver/Project.uvprojx) | PA6（TIM3_CH1）接收 PPM，测试主程序通过板载 USB 串口输出四路数据。 |
| 用 C 驱动四路电调 | [Motor/Project.uvprojx](Motor/Project.uvprojx) | PA8～PA11 输出四路 PWM，油门脉宽为 1000～2000 µs。 |
| 联调 GY-86、接收机和四路电调 | [GY86+Motor+Receiver/Project.uvprojx](GY86+Motor+Receiver/Project.uvprojx) | 已通过台架测试。日本手 CH3 控制四路电调，无有效遥控帧时输出最低油门。 |
| 学习用汇编输出电机 PWM | [Motor_Assembly/Project.uvprojx](Motor_Assembly/Project.uvprojx) | 单路电调信号实验，使用 PA8（TIM1_CH1）。 |
| 练习汇编控制板载 LED | [LED_Assembly/LED.uvprojx](LED_Assembly/LED.uvprojx) | Nucleo 的 PA5 板载 LED 练习。 |
| 新建一个 Nucleo 工程 | [Template_Nucleo/Project.uvprojx](Template_Nucleo/Project.uvprojx) | 包含启动文件、时钟配置和基本目录结构。 |

## Nucleo 模板的时钟配置

集成驱动时，从 [Template_Nucleo 工程](Template_Nucleo/Project.uvprojx) 开始。模板使用板载 ST-LINK 的 **8 MHz 时钟输出（MCO）**，由 F401 的 PH0／OSC_IN 接收，再经 PLL 得到 **84 MHz 系统时钟**。

| 配置位置 | 当时做的改动 |
| --- | --- |
| Keil → Options for Target → C/C++ → Define | 填入 `STM32F401xx,HSE_VALUE = 8000000`。`STM32F401xx` 选择 F401 的代码分支，`HSE_VALUE` 给软件计算频率用。 |
| [system_stm32f4xx.c 的 PLL 参数](Template_Nucleo/User/system_stm32f4xx.c#L362-L369) | 注释掉原来包含 F401 的 `PLL_M = 25` 分支，给 F401 单独设置 `PLL_M = 8`。使用 `PLL_N = 336`、`PLL_P = 4`，所以 `8 MHz ÷ 8 × 336 ÷ 4 = 84 MHz`。 |
| [system_stm32f4xx.c 的 SetSysClock()](Template_Nucleo/User/system_stm32f4xx.c#L652-L672) | 注释掉原来直接开启 HSE 的语句，改为先置位 `HSEBYP`，再置位 `HSEON`，然后等待硬件置位 `HSERDY`。 |

[启动汇编](Template_Nucleo/Start/startup_stm32f401xx.s#L174-L182) 的执行顺序是 `Reset_Handler → SystemInit → __main → main`。配钟由 `SystemInit()` 调用 `SetSysClock()` 完成。成功切到 PLL 后，HCLK 为 84 MHz，APB1 为 42 MHz，APB2 为 84 MHz。TIM1 的输入时钟是 84 MHz，TIM3 走 APB1 的定时器倍频，输入时钟也是 84 MHz。两者再通过各自的预分频器得到计数频率。


## Nucleo 接线表

`CN7-36` 表示 **CN7 排针的第 36 脚**。以下是当前代码已经使用的引脚。

| 模块 | 模块端 | Nucleo 端 | 用途 |
| --- | --- | --- | --- |
| GY-86 | SDA | **PC1 · CN7-36** | 软件 I²C 数据 |
| GY-86 | SCL | **PC2 · CN7-35** | 软件 I²C 时钟 |
| 乐迪 R8EF | **CH2 的 PPM 信号脚** | **PA6 · CN10-13** | TIM3_CH1 输入捕获。接收机切到蓝／紫灯模式后，CH2 输出 PPM |
| 电调 1 | 油门信号线 | **PA8 · CN10-23** | TIM1_CH1 PWM 输出，C 驱动参数 `throttle_us[0]`，汇编实验也使用这一路 |
| 电调 2 | 油门信号线 | **PA9 · CN10-21** | TIM1_CH2 PWM 输出，C 驱动参数 `throttle_us[1]` |
| 电调 3 | 油门信号线 | **PA10 · CN10-33** | TIM1_CH3 PWM 输出，C 驱动参数 `throttle_us[2]` |
| 电调 4 | 油门信号线 | **PA11 · CN10-14** | TIM1_CH4 PWM 输出，C 驱动参数 `throttle_us[3]` |
| 电机按键 | 板载 USER（B1） | **PC13** | 使用板载按键，无需额外接线 |
| LED 练习 | 板载 LD2 | **PA5** | 使用板载 LED，无需额外接线 |
| GY-86／接收机串口 | 电脑 USB | **板载 ST-LINK USB 口** | PA2／USART2_TX 已在板内接到 ST-LINK 虚拟串口 |

- **先接共地。** GY-86、接收机、电调的信号地都接 Nucleo 的 GND，例如 **CN7-8** 或 **CN10-20**。各模块的电源脚按模块规格接电源。GY-86 的 SDA／SCL 使用 3.3 V 上拉，先确认模块是否已有上拉。CN7-36 受板上焊桥配置影响，接线前确认这一脚连到 PC1。
- **若由转接板给 Nucleo 供电**，外部稳压 5 V 接 **E5V（CN7-6）**，JP5 短接 2–3，JP1 不装。需要用 ST-LINK 调试时，先接通外部电源，再插 USB。
- **测电机前先拆桨。** PA8～PA11 只送油门信号，电调由自己的电源线供电。如果主控已有独立电源，电调信号插头的 BEC 正极线留空并绝缘。

后续集成预留 **PC6／PC7** 给 USART6 蓝牙（主控 TX、RX）。


### T8FB 摇杆与 PPM 通道（日本手）

本项目的 T8FB 使用日本手（Mode 1，右手油门）和默认通道映射。R8EF 切到蓝／紫灯模式后，将 `PPM/CH2` 的信号脚接到 Nucleo 的 **PA6（CN10-13，TIM3_CH1）**，接收机与主控共地。这根线传的是整帧，表中是解码后的前四路。

| PPM 顺序 | 接收数组 | 摇杆动作 | 控制量 |
| --- | --- | --- | --- |
| CH1 | `out[0]` | 右杆左右 | 副翼／横滚（Roll） |
| CH2 | `out[1]` | 左杆上下 | 升降／俯仰（Pitch） |
| CH3 | `out[2]` | 右杆上下 | 油门（Throttle） |
| CH4 | `out[3]` | 左杆左右 | 方向／偏航（Yaw） |

`PPM/CH2` 是接收机上的插口，油门是帧内的 CH3。接收数组里的四路是遥控指令，四路电调的 PWM 由飞控根据这些输入计算后输出。

[乐迪 T8FB 手册](https://www.radiolink.com/en/t8fb_bt_manual) · [乐迪 R8EF 手册](https://www.radiolink.com/en/r8ef_manual) · [Nucleo 排针表](https://www.st.com/resource/en/user_manual/dm00105823-stm32-nucleo64-boards-mb1136-stmicroelectronics.pdf#page=59)

## 怎样打开和测试

1. 用 Keil µVision 5 打开对应的 `.uvprojx`。独立工程使用 **ARM Compiler 5**，目标器件为 **STM32F401RETx**。如果 Keil 提示缺少器件包或编译器，先补齐对应组件。
2. 点击 **Rebuild**。编译通过后，按该工程的接线连接模块，再用板载 ST-LINK 下载。
3. 要看 GY-86 曲线，烧录 GY86 工程后，在 Windows 上双击 [GY86/Open_GY86_Viewer.cmd](GY86/Open_GY86_Viewer.cmd)，选择 ST-LINK 虚拟串口并连接。串口使用 **115200、8N1**。

仓库随附 [pySerial 3.5](.viewer-deps/pyserial-3.5.dist-info/LICENSE.txt)，双击启动时会自动加载。电脑仍需要带 Tkinter 的 Python 3。如果想直接运行脚本，可先执行 `python -m pip install pyserial`，再在 `GY86` 目录执行 `python gy86_viewer.py`。传感器参数见 [GY86 说明](GY86/README.md)。

## Motor 怎么测试

打开 [Motor 工程](Motor/Project.uvprojx) 并烧录。系统时钟达到 84 MHz 后，四路都先输出 1000 µs，约 3 秒后依次输出 1100、1200、1300、1400 µs，持续约 5 秒，再全部回到 1000 µs。各通道的 PWM 周期为 20 ms。可以在 PA8～PA11 用示波器或逻辑分析仪核对脉宽。复位后重新开始测试。

## My_Receiver 怎么测试

1. 用 Keil 打开 [My_Receiver 工程](My_Receiver/Project.uvprojx)。使用 ARM Compiler 5 时，在 **Options for Target → C/C++** 启用 **C99 Mode**，再编译、烧录。测试固件按 84 MHz 系统时钟运行。
2. 将 R8EF 的 **CH2／PPM 信号接 PA6（CN10-13）**，接收机与 Nucleo 共地。用 USB 数据线把板载 ST-LINK 接到电脑，在串口助手打开对应的 COM 口，设为 **115200、8N1**。
3. 逐个拨动摇杆，看对应通道的数值是否变化。正常时每 50 ms 输出一行，例如 `PPM,1100,1500,1500,1900`，数值单位为微秒。拔掉 PPM 信号线，等待约 100 ms 后应开始出现 `PPM,INVALID`。接回后确认能重新收帧。手头已有之前的 PPM Python 窗口时，也可以用它读同一串口。

## 集成调试的四条教训

### 1. 先从实物确认油门通道

- **错做了什么**　把手上的 T8FB 当成美国手（Mode 2），以为左杆上下是油门。集成时又把 CH3 写成了 `remote_signal[3]`。
- **应该怎么做**　用调参 APP 或 PPM 窗口逐个拨杆。这台遥控器是日本手（Mode 1），右杆上下控制 CH3，代码应取 `remote_signal[2]`。
- **导致了什么后果**　`remote_signal[3]` 读到的是 CH4 偏航。油门拉到底时，程序仍可能把偏航中位附近的值送给电调，电机没有按油门杆响应。修正下标后，集成台架测试通过。
- **应该吸取什么教训**　调试前把摇杆模式、帧内通道和 C 数组下标逐一对照。接收机上的 `PPM/CH2` 是整帧输出插口。

### 2. 按板上引脚分配选定时器

- **错做了什么**　接收机驱动最初按 TIM2 编写，板上已经把 PPM 分配给 PA6 上的 TIM3_CH1。
- **应该怎么做**　按实际引脚配置 PA6 的 AF2 和 TIM3_CH1，使用 `TIM3_IRQHandler`。TIM3 每微秒计数一次，用更新中断累加每次回绕的 65536 个计数，将 16 位捕获值扩展为 32 位时间戳。
- **导致了什么后果**　按 TIM2 配置时，PA6 上的信号进不了预期的捕获通道。换到 TIM3 时还要处理 65.536 ms 的回绕，单用 16 位计数差无法覆盖 100 ms 接收超时。
- **应该吸取什么教训**　动手前对照引脚表确认复用功能、定时器通道、中断和计数位宽。换外设后要验证跨回绕的脉冲间隔和断信号超时。

### 3. 新工程先核对时钟树

- **错做了什么**　新建工程时沿用定时器按 84 MHz 工作的预设，对时钟配置的核对放得太晚。
- **应该怎么做**　从 Nucleo 模板继承时钟配置，确认 ST-LINK 的 8 MHz MCO 实际接入 HSE 旁路，经 PLL 得到 84 MHz，并核对 TIM1、TIM3 的输入时钟。
- **导致了什么后果**　只复用原来的定时器分频时，一旦时钟源或分频有偏差，PPM 测出来的微秒值和电调实际收到的 PWM 脉宽都会按比例偏离预期。
- **应该吸取什么教训**　把时钟配置和驱动一起交接。在实际供电方式下核对时基，再判断脉宽或超时逻辑。

### 4. 把慢传感器的转换等待算入主循环

- **错做了什么**　最初的 GY-86 读取会在一次调用里等完 MS5611 的两次转换，集成前没有先算这段等待占用多少时间。
- **应该怎么做**　当前集成只读取 MPU6050 和 HMC5883L。后续如果恢复气压计，把发起转换和到时读结果拆成两次处理。
- **导致了什么后果**　原实现等压力和温度转换各约 10 ms，光气压计就让同一轮主循环多等约 20 ms，延后读取遥控数据和更新电机输出。
- **应该吸取什么教训**　先量每个驱动的耗时，再按主循环的周期安排采样和控制。能在单独工程里读出数据，也要验证放进集成循环后的时序。

## 目录怎么看

独立工程通常用 `User/` 放主程序，`Hardware/` 放外设驱动，`Start/` 放启动文件和芯片头文件，`System/` 放共用延时函数。Keil 的目标文件和个人界面设置由本机生成。
