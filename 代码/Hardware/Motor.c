#include "stm32f10x.h"                  // Device header
#include "PWM.h"
#include "Motor.h"

/*
 * TB6612 双电机接线：
 *   A 通道：PWMA←PA2   AIN1←PA4   AIN2←PA5   AO1/AO2→电机A
 *   B 通道：PWMB←PA1   BIN1←PA6   BIN2←PA7   BO1/BO2→电机B
 *   STBY←3.3V（必须接高，否则两个电机都不转）
 *   VCC←3.3V   VM←电机电源   GND←共地
 */

/**
  * 函    数：直流电机初始化（两个电机）
  * 参    数：无
  * 返 回 值：无
  */
void Motor_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB的时钟
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);	//PA4/PA5（A方向）、PA6/PA7（B方向）、PA8（C方向）
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_12 | GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);	//PB0（C方向）、PB12/PB13（D方向）
	
	/*方向脚默认拉低，上电时所有电机都不转*/
	GPIO_ResetBits(GPIOA, GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8);
	GPIO_ResetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_12 | GPIO_Pin_13);
	
	PWM_Init();													//初始化PWM：PA2=CH3（A），PA1=CH2（B）
}

/**
  * 函    数：设置电机A的速度
  * 参    数：Speed 速度，范围：-100~100，正为正转，负为反转，0为停
  * 返 回 值：无
  */
void Motor_SetSpeedA(int8_t Speed)
{
	if (Speed >= 0)							//正转
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_5);	//AIN1高
		GPIO_ResetBits(GPIOA, GPIO_Pin_4);	//AIN2低
		PWM_SetCompare3(Speed);				//PA2占空比
	}
	else									//反转
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_5);	//AIN1低
		GPIO_SetBits(GPIOA, GPIO_Pin_4);	//AIN2高
		PWM_SetCompare3(-Speed);			//取绝对值给PWM
	}
}

/**
  * 函    数：设置电机B的速度
  * 参    数：Speed 速度，范围：-100~100，正为正转，负为反转，0为停
  * 返 回 值：无
  */
void Motor_SetSpeedB(int8_t Speed)
{
	if (Speed >= 0)							//正转
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_7);	//BIN1高
		GPIO_ResetBits(GPIOA, GPIO_Pin_6);	//BIN2低
		PWM_SetCompare2(Speed);				//PA1占空比
	}
	else									//反转
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_7);	//BIN1低
		GPIO_SetBits(GPIOA, GPIO_Pin_6);	//BIN2高
		PWM_SetCompare2(-Speed);			//取绝对值给PWM
	}
}

void Motor_SetSpeedC(int8_t Speed)
{
	if (Speed >= 0)							//正转
	{
		GPIO_SetBits(GPIOA, GPIO_Pin_8);	//AIN1高
		GPIO_ResetBits(GPIOB, GPIO_Pin_0);	//AIN2低
		PWM_SetCompare4(Speed);				//PA3占空比
	}
	else									//反转
	{
		GPIO_ResetBits(GPIOA, GPIO_Pin_8);	//AIN1低
		GPIO_SetBits(GPIOB, GPIO_Pin_0);	//AIN2高
		PWM_SetCompare4(-Speed);			//取绝对值给PWM
	}
}
void Motor_SetSpeedD(int8_t Speed)
{
	if (Speed >= 0)							//正转
	{
		GPIO_SetBits(GPIOB, GPIO_Pin_12);	//BIN1高
		GPIO_ResetBits(GPIOB, GPIO_Pin_13);	//BIN2低
		PWM_SetCompare1(Speed);				//PA1占空比
	}
	else									//反转
	{
		GPIO_ResetBits(GPIOB, GPIO_Pin_12);	//BIN1低
		GPIO_SetBits(GPIOB, GPIO_Pin_13);	//BIN2高
		PWM_SetCompare1(-Speed);			//取绝对值给PWM
	}
}
/**
  * 函    数：两个电机同速同向（保留原来的接口）
  * 参    数：Speed 速度，范围：-100~100
  * 返 回 值：无
  */
void Motor_SetSpeed(int8_t Speed)
{
	Motor_SetSpeedA(Speed);
	Motor_SetSpeedB(Speed);
	Motor_SetSpeedC(Speed);
	Motor_SetSpeedD(Speed);
}

void Motor_TurnLeft(void)
{
	Motor_SetSpeedA(-MOTOR_TURN);		//左侧反转
	Motor_SetSpeedB( MOTOR_TURN);
	Motor_SetSpeedC(-MOTOR_TURN);		//右侧正转
	Motor_SetSpeedD( MOTOR_TURN);
}

/**
  * 函    数：原地右转（左侧A、B正转，右侧C、D反转）
  * 参    数：无
  * 返 回 值：无
  */
void Motor_TurnRight(void)
{
	Motor_SetSpeedA( MOTOR_TURN);		//左侧正转
	Motor_SetSpeedB(-MOTOR_TURN);
	Motor_SetSpeedC( MOTOR_TURN);		//右侧反转
	Motor_SetSpeedD(-MOTOR_TURN);
}
