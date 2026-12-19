#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f10x.h"                  // Device header

#define MOTOR_TURN	60		//原地转弯时的速度，范围0~100

void Motor_Init(void);
void Motor_SetSpeedA(int8_t Speed);
void Motor_SetSpeedB(int8_t Speed);
void Motor_SetSpeedC(int8_t Speed);
void Motor_SetSpeedD(int8_t Speed);
void Motor_SetSpeed(int8_t Speed);
void Motor_TurnLeft(void);
void Motor_TurnRight(void);

#endif
