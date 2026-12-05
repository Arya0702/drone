# 四轴飞行器课程工程 · FHX 分支

这里有五个面向 NUCLEO-F401RE 的独立 Keil 工程。先打开要调试的模块，按下面的表接线，再在 Keil 里编译和下载。

## 从哪里开始

| 我想做什么 | 打开哪个工程 | 目前状态 |
| --- | --- | --- |
| 读取 GY-86，看看传感器数据怎么变化 | [GY86/Project.uvprojx](GY86/Project.uvprojx) | 有 Python 窗口，可看三轴加速度、角速度、磁场、气压和两路温度。固件已通过编译和链接，窗口已用模拟数据验证，完整板卡到电脑的串口联测待确认。 |
| 读遥控器的四路舵量 | [My_Receiver/Project.uvprojx](My_Receiver/Project.uvprojx) | PA6（TIM3_CH1）接收 PPM，测试主程序通过板载 USB 串口输出四路数据。 |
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

**板上时钟连线和芯片旁路位要分别确认。** 按 ST 手册，`MB1136 C-02` 及以后出厂默认接通 ST-LINK 的 MCO，`C-01` 默认未接通。具体修订号看板背面贴纸。F401 上电后 `HSEBYP` 默认是 0，由模板在启动时置 1。[ST 板卡手册 §7.9.1](https://www.st.com/resource/en/user_manual/dm00105823-nucleo-f401re-user-manual-stmicroelectronics.pdf#page=25) · [STM32F401 参考手册 §6.3.1](https://www.st.com/resource/en/reference_manual/DM00096844.pdf#page=103)

**用转接板供电时，拔掉 USB 做一次冷启动。** [模板 main.c](Template_Nucleo/User/main.c#L3-L8) 把启动后的频率写到 `TestSystemClock`。`84000000` 表示已切到 PLL。如果等待 HSE 就绪超时，模板会留在内部 HSI，读数为 `16000000`。读取这次冷启动的值时，调试器应以不复位的方式附加。

## Nucleo 接线表

`CN7-36` 表示 **CN7 排针的第 36 脚**。以下是当前代码已经使用的引脚。

| 模块 | 模块端 | Nucleo 端 | 用途 |
| --- | --- | --- | --- |
| GY-86 | SDA | **PC1 · CN7-36** | 软件 I²C 数据 |
| GY-86 | SCL | **PC2 · CN7-35** | 软件 I²C 时钟 |
| 乐迪 R8EF | **CH2 的 PPM 信号脚** | **PA6 · CN10-13** | TIM3_CH1 输入捕获。接收机切到蓝／紫灯模式后，CH2 输出 PPM |
| 单路电调 | 油门信号线 | **PA8 · CN10-23** | TIM1_CH1 PWM 输出 |
| 电机按键 | 板载 USER（B1） | **PC13** | 使用板载按键，无需额外接线 |
| LED 练习 | 板载 LD2 | **PA5** | 使用板载 LED，无需额外接线 |
| GY-86／接收机串口 | 电脑 USB | **板载 ST-LINK USB 口** | PA2／USART2_TX 已在板内接到 ST-LINK 虚拟串口 |

- **先接共地。** GY-86、接收机、电调的信号地都接 Nucleo 的 GND，例如 **CN7-8** 或 **CN10-20**。各模块的电源脚按模块规格接电源。GY-86 的 SDA／SCL 使用 3.3 V 上拉，先确认模块是否已有上拉。CN7-36 受板上焊桥配置影响，接线前确认这一脚连到 PC1。
- **若由转接板给 Nucleo 供电**，外部稳压 5 V 接 **E5V（CN7-6）**，JP5 短接 2–3，JP1 不装。需要用 ST-LINK 调试时，先接通外部电源，再插 USB。
- **测电机前先拆桨。** PA8 只送油门信号，电调由自己的电源线供电。如果主控已有独立电源，电调信号插头的 BEC 正极线留空并绝缘。

后续集成预留 **PA9／PA10／PA11** 给 TIM1_CH2–CH4，**PC6／PC7** 给 USART6 蓝牙（主控 TX、RX）。当前分支只有 PA8 单路电调实验，也没有蓝牙驱动。

排针位置与供电跳帽见 [ST Nucleo-64 手册 UM1724](https://www.st.com/resource/en/user_manual/um1724-.pdf#page=59)，接收机模式见 [乐迪 R8EF 手册](https://www.radiolink.com/en/r8ef_manual)。

## 怎样打开和测试

1. 用 Keil µVision 5 打开对应的 `.uvprojx`。独立工程使用 **ARM Compiler 5**，目标器件为 **STM32F401RETx**。如果 Keil 提示缺少器件包或编译器，先补齐对应组件。
2. 点击 **Rebuild**。编译通过后，按该工程的接线连接模块，再用板载 ST-LINK 下载。
3. 要看 GY-86 曲线，烧录 GY86 工程后，在 Windows 上双击 [GY86/Open_GY86_Viewer.cmd](GY86/Open_GY86_Viewer.cmd)，选择 ST-LINK 虚拟串口并连接。串口使用 **115200、8N1**。

仓库随附 [pySerial 3.5](.viewer-deps/pyserial-3.5.dist-info/LICENSE.txt)，双击启动时会自动加载。电脑仍需要带 Tkinter 的 Python 3。如果想直接运行脚本，可先执行 `python -m pip install pyserial`，再在 `GY86` 目录执行 `python gy86_viewer.py`。传感器参数见 [GY86 说明](GY86/README.md)。

## My_Receiver 怎么测试

1. 用 Keil 打开 [My_Receiver 工程](My_Receiver/Project.uvprojx)。使用 ARM Compiler 5 时，在 **Options for Target → C/C++** 启用 **C99 Mode**，再编译、烧录。测试固件按 84 MHz 系统时钟运行。
2. 将 R8EF 的 **CH2／PPM 信号接 PA6（CN10-13）**，接收机与 Nucleo 共地。用 USB 数据线把板载 ST-LINK 接到电脑，在串口助手打开对应的 COM 口，设为 **115200、8N1**。
3. 逐个拨动摇杆，看对应通道的数值是否变化。正常时每 50 ms 输出一行，例如 `PPM,1100,1500,1500,1900`，数值单位为微秒。拔掉 PPM 信号线，等待约 100 ms 后应开始出现 `PPM,INVALID`。接回后确认能重新收帧。手头已有之前的 PPM Python 窗口时，也可以用它读同一串口。

这份驱动仍待上板验证。特别是 TIM3 刚回绕、`CCR1` 与 `CNT` 恰好相等时，捕获时间戳仍可能少算一圈。

## 目录怎么看

独立工程通常用 `User/` 放主程序，`Hardware/` 放外设驱动，`Start/` 放启动文件和芯片头文件，`System/` 放共用延时函数。Keil 的目标文件和个人界面设置由本机生成。
