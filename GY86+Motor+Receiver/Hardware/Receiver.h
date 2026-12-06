#ifndef __RECEIVER_H
#define __RECEIVER_H
#include "stm32f4xx.h"
#include "stdbool.h"
void Receiver_Init(void);
bool Receiver_read_succeed(uint32_t out[4]);

#endif
