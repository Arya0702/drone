
#ifndef HM10_H
#define HM10_H

#include "stm32f4xx.h"

#define HM10_BAUD_RATE 9600U

/* 函数说明：初始化 PC6/PC7 的 USART6，格式为 9600、8N1。 */
void HM10_Init(void);
/* 函数说明：从接收缓冲区读取一个有效命令；无数据时返回 0。 */
uint8_t HM10_GetChar(void);
/* 函数说明：串口接收中断，将字符 0～3 放入缓冲区。 */
void USART6_IRQHandler(void);
/* 函数说明：开始发送一段文本，发送期间文本必须保持有效；忙时返回 0。 */
uint8_t HM10_SendText(const char *text);
/* 函数说明：查询是否还有尚未交给串口的文本。 */
uint8_t HM10_IsSending(void);
/* 函数说明：串口空闲时发送一个字节，主循环持续调用，不等待。 */
void HM10_SendTask(void);
/* 函数说明：丢弃尚未发送的文本，已经进入串口或 HM10 的字节无法撤回。 */
void HM10_StopSend(void);

#endif
