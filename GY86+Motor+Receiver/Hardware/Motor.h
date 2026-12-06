#ifndef __MOTOR_H
#define __MOTOR_H
#include "stm32f4xx.h"
void Motor_Init(void);
void Motor_SetThrottle(const uint32_t throttle_us[4]);

#endif
