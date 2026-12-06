#include "GY86.h"
#include "stdbool.h"
#include "Delay.h"
#include "Motor.h"
#include "Receiver.h"

int main(void)
{
	uint32_t remote_signal[4];
	uint32_t throttle_us[4];
	const uint32_t min_throttle_us[4] = {1000U, 1000U, 1000U, 1000U};//出于安全，没收到信号时就给最低油门
    GY86_RawData_Typedef raw = {0};
    GY86_Data_Typedef data = {0};
	uint8_t i;
	
	//初始化
	GY86_Init();
	Receiver_Init();
	Motor_Init();
	
    while (1)
    {
		//task1:读取gy86
		GY86_ClearError();		//每次读取GY86前，清除上一次的错误标志位
		GY86_ReadRaw(&raw);
		if(GY86_GetError())		//本次GY86数据无效
		{
			//做错误提示....
		}
		else
		{
			//蓝牙输出GY86数据，尚未集成蓝牙
			GY86_Convert(&raw, &data);
		}
		
		//task2:遥控器控制电机
		if(Receiver_read_succeed(remote_signal) == true)
		{
			for(i = 0; i<4; i++)
			{
				throttle_us[i] = remote_signal[2];
			}
			Motor_SetThrottle(throttle_us);
		}
			
		else
			Motor_SetThrottle(min_throttle_us);
    }
}
