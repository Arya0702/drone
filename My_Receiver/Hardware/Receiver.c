#include "Receiver.h"
#include "stdbool.h"
#define MAX_CHANNEL_GAP_us 2200U
#define MIN_CHANNEL_GAP_us 800U	/*通道有效阈值 800us~2200us*/
#define MIN_SYNC_GAP_us 3000U	/*同步间隔最低阈值 3000 us*/
#define TIMEOUT_GAP_us	100000U	/*超时间隔100ms，超过此区间，认为遥控器断联，需重新同步*/
#define IRQ_TIM3_ID 29			/*TIM3中断号*/

static volatile bool sync_ok = false;	/*同步标志位，指示是否帧同步*/
static volatile int channel_cnt = 0; /*通道计数器，指示当前通道*/
static volatile uint32_t last = 0XFFFFFFFFU;
static volatile uint32_t now = 0U;
static volatile uint32_t building[8];
static volatile uint32_t latest[4];
static volatile uint32_t last_release_time = 0U;
static volatile uint32_t timebase_us = 0U;	//统一时间戳
static volatile bool have_frame = false;	//数据帧就绪标志

void TIM3_Init(void)
{
	//PA6初始化
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
	
	GPIOA->MODER &= ~(0X00003000);
	GPIOA->MODER |= 0X00002000;		//GPIO_MODER，复用模式（输入输出方向由TIM3配置）
	GPIOA->PUPDR &= ~(0X00003000);
	GPIOA->PUPDR |= 0X00002000;  	//GPIO_PUPDR，下拉
	GPIOA->AFR[0] &= ~(0X0F000000);
	GPIOA->AFR[0] |= 0X02000000;	//GPIO_AFRL，复用PA6，AF2
	
	//输入信号选择，默认CK_INT,84MHz
	
	//时基单元初始化
	TIM3->PSC = 83UL;				//CNT技术频率1MHz
	TIM3->ARR = 65535UL; 
	TIM3->EGR |= 1U;				//使PSC参数生效
	TIM3->SR &= ~(1UL);				//清UIF
	
	//选择输入捕获模式
	TIM3->CCMR1 &= ~(0X0003);
	TIM3->CCMR1 |= 0X0001;
	
	//输入信号极性选择高极性，上升沿有效，开启OC1
	TIM3->CCER |= 0X1;
	
	//中断请求配置,IRQ_TIM3_ID = 29（坑：中断请求放在PSC写入之前，因为需要手动产生一个UG，会导致触发更新中断）
	TIM3->DIER |= 0X0003UL;			//使能CC1E、UIE
	
	NVIC->IP[IRQ_TIM3_ID]   &= 0X00;
	NVIC->IP[IRQ_TIM3_ID]   |= 0X60;	//优先级值：0110b
	
	uint32_t aircr = SCB->AIRCR;	//写入AIRCR，需要在[31,16]同步写入密匙
	aircr &= ~(0XFFFF0700);
	aircr  |= 0X05FA0500;		//优先级分组：2:2
	SCB->AIRCR = aircr;
	
	NVIC->ICPR[0] = 1U<<29;		//清除NVIC挂起标志
	NVIC->ISER[0] = 1U<<29;		//使能TIM3中断
	
	//开启计数器
	TIM3->CR1 |= 0X1;
}


/*PPM信号接收，控制帧发布*/
void TIM3_IRQHandler(void)	
{

	if((TIM3->SR>>9) % 2 == 0	//OC1触发中断
	   && (TIM3->SR>>1) % 2 == 1)
	{
		TIM3->SR &= ~(2UL);		//清CCIIF
		uint32_t dt;	
		
		now = timebase_us + TIM3->CCR1;
		if(last == 0XFFFFFFFF)
		{
			last = now;		//第一次输入捕获，只需记录当前时刻
			return;
		}
		
		dt = now - last;	//无符号数加减是模运算，跨计数器回绕可以直接减
		last = now;
		if(sync_ok == false)/*未同步*/
		{
			if(dt >= MIN_SYNC_GAP_us)	/*帧同步成功*/
			{
				sync_ok = true;
				channel_cnt = 0;								/*准备接受各通道脉冲*/
			}
			return;												/*若是噪声，不处理*/
		}

		else				/*已同步*/			
		{
			if(dt >= MIN_CHANNEL_GAP_us && dt <= MAX_CHANNEL_GAP_us && channel_cnt < 8)	/*有效通道*/
			{
				building[channel_cnt++] = dt;
			}
			else if(dt >= MIN_SYNC_GAP_us && channel_cnt == 8)	/*检测到下一个同步间隔，发布上一组有效通道数据，记录发布时间*/
					
			{
				channel_cnt -= 4;
				while(--channel_cnt >= 0) latest[channel_cnt] = building[channel_cnt];
				channel_cnt = 0;								/*最后一次循环后，cnt = -1*/
				last_release_time = timebase_us + TIM3->CCR1;
				have_frame = true;
			}
			else 
			{
				sync_ok = false;
			}
			return;
		}
	}
	
	else if(TIM3->SR % 2 == 1)
	{
		TIM3->SR &= ~(1UL);		//清UIF
		
		timebase_us += 65536;
		return;
	}
	
	else						/*说明发生了overcapture*/
	{
		TIM3->SR &= ~(0X0202);		//清CC1IF和CC1OF
		sync_ok = false;			//错帧
		return;
	}
}

bool Receiver_read_succeed(uint32_t out[4])
{
	uint32_t primask = __get_PRIMASK();
	uint8_t i;
	bool ok = false;
	__disable_irq();			//屏蔽可编程中断
	
	uint32_t current_time_us = timebase_us + TIM3->CNT;
	
	if((TIM3->SR & TIM_SR_UIF) != 0U)
	{
		current_time_us = timebase_us + TIM3->CNT + 65536U;	//如果读数据时恰好赶上cnt回绕，计算当前时间＋65535us 
	}

	if(have_frame == false)
	{
		ok = false;
	}
	
	else if(current_time_us - last_release_time > TIMEOUT_GAP_us)	//数据超时或没有有效数据帧
	{
		ok = false;
	}
	
	else
	{
		for(i = 0; i < 4; i++)
		{
			out[i] = latest[i];
		}
		ok = true;
	}

	__set_PRIMASK(primask);		//恢复中断转态
	
	return ok;
}
