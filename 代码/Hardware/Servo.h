#ifndef __SERVO_H
#define __SERVO_H

#include "stm32f10x.h"                  // Device header

/*
 * 硬件接线（SG90 / MG90S 等 50Hz 舵机）：
 *   信号线（橙/黄）→ PA2（TIM2_CH3，板上原来接电机 A 的 PWMA）
 *   电源（红）    → 5V（舵机堵转电流大，建议外接 5V 电源，并与 STM32 共地）
 *   地（棕/黑）   → GND
 *
 * 脉宽与角度对应（SG90 常见值）：
 *   0°   → 500us
 *   180° → 2500us
 * 不同舵机实际行程有差异：若转到 0°/180° 时舵机"嗡嗡"响或顶住，
 * 把下面两个脉宽宏往中间收（例如 600 / 2400），重新下载即可。
 */
#define SERVO_MIN_PULSE_US	500			//0°对应的脉宽，单位us
#define SERVO_MAX_PULSE_US	2500		//180°对应的脉宽，单位us
#define SERVO_MIN_ANGLE		0			//最小角度
#define SERVO_MAX_ANGLE		180			//最大角度
#define SERVO_CENTER_ANGLE	90			//中位角度，上电默认停在这里

void Servo_Init(void);
void Servo_SetAngle(uint8_t Angle);
void Servo_SetPulse(uint16_t PulseUs);
uint8_t Servo_GetAngle(void);
uint16_t Servo_GetPulse(void);
void Servo_MoveTo(uint8_t Angle, uint16_t DurationMs);

#endif
