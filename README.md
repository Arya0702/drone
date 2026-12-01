# 四轴飞行器课程工程 · FHX 分支

这条分支保留了已有的 CubeMX 总工程，也收录了五个 STM32F401RE 的独立 Keil 工程。如果你刚拿到代码，建议先打开要调试的那个小工程，确认单个模块能工作，再进行集成。

## 从哪里开始

| 我想做什么 | 打开哪个工程 | 目前状态 |
| --- | --- | --- |
| 读取 GY-86，看看传感器数据怎么变化 | [GY86/Project.uvprojx](GY86/Project.uvprojx) | 有 Python 窗口，可看三轴加速度、角速度、磁场、气压和两路温度。固件已通过编译和链接，窗口已用模拟数据验证，完整板卡到电脑的串口联测待确认。 |
| 读遥控器的四路舵量 | [My_Receiver/Project.uvprojx](My_Receiver/Project.uvprojx) | **正在调试，仍有未修的 BUG。** PPM 输入分配在 PA6（TIM3_CH1），修复并验证后再用于集成。 |
| 学习用汇编输出电机 PWM | [Motor_Assembly/Project.uvprojx](Motor_Assembly/Project.uvprojx) | 单路电调信号实验，使用 PA8（TIM1_CH1）。 |
| 练习汇编控制板载 LED | [LED_Assembly/LED.uvprojx](LED_Assembly/LED.uvprojx) | Nucleo 的 PA5 板载 LED 练习。 |
| 新建一个 Nucleo 工程 | [Template_Nucleo/Project.uvprojx](Template_Nucleo/Project.uvprojx) | 包含启动文件、时钟配置和基本目录结构。 |

原来的 CubeMX 工程入口是 [Drone.ioc](Drone.ioc)，对应的 Keil 工程在 [MDK-ARM](MDK-ARM)。各独立工程都可以单独打开。

## 怎样打开和测试

1. 用 Keil µVision 5 打开对应的 `.uvprojx`。独立工程使用 **ARM Compiler 5**，目标器件为 **STM32F401RETx**。如果 Keil 提示缺少器件包或编译器，先补齐对应组件。
2. 点击 **Rebuild**。编译通过后，按该工程的接线连接模块，再用板载 ST-LINK 下载。
3. 如果要看 GY-86 曲线，按 [GY86 的接线说明](GY86/README.md) 连接传感器。安装带 Tkinter 的 Python 3，并安装 `pyserial`。在 `GY86` 目录运行下面的命令，选择 Nucleo 的 ST-LINK 虚拟串口并连接。串口速率为 **115200**。

   ```powershell
   python -m pip install pyserial
   python gy86_viewer.py
   ```

## My_Receiver 待完成

TIM3 只有 16 位。捕获边沿与计数回绕接近时，时间戳还有可能算错。修好后优先验证三件事：

- 拨动一个摇杆，观察对应的一路舵量，确认通道顺序。
- 连续接收多帧，确认跨计数回绕时舵量依然有效。
- 断开 PPM 信号，确认超过 100 ms 后数据失效，接回后能重新同步。

当前接收机的 `main.c` 只启动接收驱动，串口输出与舵量窗口还未接入这个工程。

## 目录怎么看

独立工程通常用 `User/` 放主程序，`Hardware/` 放外设驱动，`Start/` 放启动文件和芯片头文件，`System/` 放共用延时函数。Keil 的目标文件和个人界面设置由本机生成。
