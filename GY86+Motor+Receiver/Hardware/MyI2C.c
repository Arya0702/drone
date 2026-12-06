#include "MyI2C.h"
#include "Delay.h"


//PC1 模拟 SDA, PC2 模拟 SCL

// I2C通信基本操作：写SCL
void My_I2C_W_SCL(uint8_t BitValue)
{
//	GPIO_WriteBit(GPIOC, GPIO_Pin_2, (BitAction)BitValue);
	if(BitValue == 1)
	{
		GPIOC->BSRR = (1U << 2);
	}
	else
	{
		GPIOC->BSRR = (1U << (16+2));
	}
	
	Delay_us(5);
}

// I2C通信基本操作：写SDA
void My_I2C_W_SDA(uint8_t BitValue)
{
//	GPIO_WriteBit(GPIOC, GPIO_Pin_1, (BitAction)BitValue);
	if(BitValue == 1)
	{
		GPIOC->BSRR = (1U << 1);
	}
	else
	{
		GPIOC->BSRR = (1U << (16+1));
	}
	Delay_us(5);
}

// I2C通信基本操作：读SCL
uint8_t My_I2C_R_SCL(void)
{
//	return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_2);
	return (uint8_t)((GPIOC->IDR >> 2) & 1U);
}

// I2C通信基本操作：读SDA
uint8_t My_I2C_R_SDA(void)
{
//	return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_1);
	return (uint8_t)((GPIOC->IDR >> 1) & 1U);
}

//GPIO初始化
void My_I2C_Init(void)
{
//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
//	GPIO_InitStruct.GPIO_Pin  = GPIO_Pin_1 | GPIO_Pin_2;
//	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
//	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
//	GPIO_InitStruct.GPIO_OType = GPIO_OType_OD;
//	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
//	GPIO_Init(GPIOC, &GPIO_InitStruct);
	GPIOC->MODER &= ~(GPIO_MODER_MODER1 | GPIO_MODER_MODER2);
	GPIOC->MODER |= (GPIO_MODER_MODER1_0 | GPIO_MODER_MODER2_0);  
	GPIOC->OTYPER |= (GPIO_OTYPER_OT_1 | GPIO_OTYPER_OT_2);
	GPIOC->OSPEEDR &= ~(GPIO_OSPEEDER_OSPEEDR1 | GPIO_OSPEEDER_OSPEEDR2);
	GPIOC->OSPEEDR |= (GPIO_OSPEEDER_OSPEEDR1_0 | GPIO_OSPEEDER_OSPEEDR2_0);
	GPIOC->PUPDR &= ~(GPIO_PUPDR_PUPDR1 | GPIO_PUPDR_PUPDR2);
	GPIOC->PUPDR |= (GPIO_PUPDR_PUPDR1_0 | GPIO_PUPDR_PUPDR2_0);
	
	
//	GPIO_SetBits(GPIOC, GPIO_Pin_1 | GPIO_Pin_2); 	//释放所有总线
	GPIOC->BSRR = (GPIO_BSRR_BS_2 | GPIO_BSRR_BS_1);

}

//起始信号，兼容重复起始
void My_I2C_Start(void)
{
	My_I2C_W_SDA(1);
	My_I2C_W_SCL(1);
	
	My_I2C_W_SDA(0);
	My_I2C_W_SCL(0);	//所有时序单元都以SCL低电平结束，方便各时序单元拼接
}

//终止信号
void My_I2C_Stop(void)
{
	My_I2C_W_SDA(0);
	
	My_I2C_W_SCL(1);
	My_I2C_W_SDA(1);
}

//发送单字节
void My_I2C_SendByte(uint8_t Byte)
{
	int8_t i;
	for(i = 7; i>=0; i--)
	{
		My_I2C_W_SDA((Byte >> i) & 1);		//高位先行
		My_I2C_W_SCL(1);
		My_I2C_W_SCL(0);
	}
}


//接收单字节
uint8_t My_I2C_ReceiveByte(void)
{
	uint8_t Buffer = 0x00;
	int8_t i;
	My_I2C_W_SDA(1);
	
	for(i = 7; i>=0; i--)
	{
		My_I2C_W_SCL(1);
	    Buffer |= (My_I2C_R_SDA() << i);  	//高位先行
		My_I2C_W_SCL(0);
	}
	return Buffer;
}

//发送应答
void My_I2C_SendACK(uint8_t ACK)
{
	My_I2C_W_SDA(ACK);
	My_I2C_W_SCL(1);
	My_I2C_W_SCL(0);
}

//接收应答
uint8_t My_I2C_ReceiveACK(void)
{
	uint8_t ACK = 0x00;
	My_I2C_W_SDA(1);
	
	My_I2C_W_SCL(1);
	ACK = My_I2C_R_SDA();
	My_I2C_W_SCL(0);
	
	return ACK;
}

