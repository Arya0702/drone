#ifndef __MYI2C_H
#define __MYI2C_H

#include "stm32f4xx.h"
//总线操作函数
void My_I2C_W_SCL(uint8_t BitValue);
void My_I2C_W_SDA(uint8_t BitValue);
uint8_t My_I2C_R_SCL(void);
uint8_t My_I2C_R_SDA(void);

//软件I2C初始化函数
void My_I2C_Init(void);

//6个基本时序单元函数
void My_I2C_Start(void);
void My_I2C_Stop(void);
void My_I2C_SendByte(uint8_t Byte);
uint8_t My_I2C_ReceiveByte(void);
void My_I2C_SendACK(uint8_t ACK);
uint8_t My_I2C_ReceiveACK(void);

#endif
