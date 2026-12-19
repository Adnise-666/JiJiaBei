#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Servo.h"

/*
 * 控制原理：
 *   舵机要的是 50Hz（周期 20ms）的 PWM，高电平宽度 0.5~2.5ms 对应 0~180°。
 *   TIM2 挂在 APB1 上，定时器时钟 72MHz：
 *     72MHz / 72 = 1MHz  → 计 1 个数就是 1us
 *     计数 20000 个数     → 20ms 周期
 *   所以 CCR = 脉宽(us)，改 CCR 就是改角度，不用再算占空比。
 */

static uint8_t  Servo_Angle = SERVO_CENTER_ANGLE;	//当前角度
static uint16_t Servo_Pulse = 0;					//当前脉宽，单位us

/**
  * 函    数：角度转脉宽（内部使用）
  * 参    数：Angle 角度，范围：0~180
  * 返 回 值：对应的脉宽，单位us
  */
static uint16_t Servo_AngleToPulse(uint8_t Angle)
{
	if (Angle > SERVO_MAX_ANGLE) Angle = SERVO_MAX_ANGLE;		//越界钳位
	if ((int16_t)Angle < SERVO_MIN_ANGLE) Angle = SERVO_MIN_ANGLE;
	
	return (uint16_t)(SERVO_MIN_PULSE_US +
			(uint32_t)Angle * (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) /
			(SERVO_MAX_ANGLE - SERVO_MIN_ANGLE));				//整数运算，避免用浮点
}

/**
  * 函    数：舵机初始化
  * 参    数：无
  * 返 回 值：无
  * 注意事项：初始化后舵机会转到中位 90°，避免上电时乱甩
  */
void Servo_Init(void)
{
	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);		//开启TIM2的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOA的时钟
	
	/*GPIO初始化：PA2复用推挽输出，交给TIM2_CH3控制*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	/*配置时钟源*/
	TIM_InternalClockConfig(TIM2);								//选择内部时钟
	
	/*时基单元：1us一个计数，20000个计数=20ms=50Hz*/
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 20000 - 1;			//ARR：一个PWM周期20ms
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;			//PSC：72MHz→1MHz
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	/*输出比较：PWM模式1，高电平有效，CCR就是脉宽*/
	Servo_Pulse = Servo_AngleToPulse(SERVO_CENTER_ANGLE);
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = Servo_Pulse;				//初始脉宽=90°对应的1500us
	TIM_OC3Init(TIM2, &TIM_OCInitStructure);					//TIM2_CH3→PA2
	
	/*预装载使能：改CCR时在本周期结束后才生效，不会出现半截波形抖动*/
	TIM_OC3PreloadConfig(TIM2, TIM_OCPreload_Enable);
	TIM_ARRPreloadConfig(TIM2, ENABLE);
	
	/*TIM使能*/
	TIM_Cmd(TIM2, ENABLE);
	
	Servo_Angle = SERVO_CENTER_ANGLE;							//记录当前状态
}

/**
  * 函    数：设置舵机角度
  * 参    数：Angle 角度，范围：0~180，超范围自动钳位
  * 返 回 值：无
  */
void Servo_SetAngle(uint8_t Angle)
{
	if (Angle > SERVO_MAX_ANGLE) Angle = SERVO_MAX_ANGLE;
	if ((int16_t)Angle < SERVO_MIN_ANGLE) Angle = SERVO_MIN_ANGLE;
	
	Servo_Angle = Angle;
	Servo_Pulse = Servo_AngleToPulse(Angle);
	TIM_SetCompare3(TIM2, Servo_Pulse);							//CCR=脉宽(us)
}

/**
  * 函    数：直接设置脉宽（用来标定舵机的实际行程）
  * 参    数：PulseUs 脉宽，单位us，范围：SERVO_MIN_PULSE_US~SERVO_MAX_PULSE_US
  * 返 回 值：无
  */
void Servo_SetPulse(uint16_t PulseUs)
{
	if (PulseUs < SERVO_MIN_PULSE_US) PulseUs = SERVO_MIN_PULSE_US;
	if (PulseUs > SERVO_MAX_PULSE_US) PulseUs = SERVO_MAX_PULSE_US;
	
	Servo_Pulse = PulseUs;
	Servo_Angle = (uint8_t)((uint32_t)(PulseUs - SERVO_MIN_PULSE_US) *
			(SERVO_MAX_ANGLE - SERVO_MIN_ANGLE) /
			(SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US));			//反算角度，供显示用
	TIM_SetCompare3(TIM2, PulseUs);
}

/**
  * 函    数：读取当前角度
  * 返 回 值：当前角度，范围：0~180
  */
uint8_t Servo_GetAngle(void)
{
	return Servo_Angle;
}

/**
  * 函    数：读取当前脉宽
  * 返 回 值：当前脉宽，单位us
  */
uint16_t Servo_GetPulse(void)
{
	return Servo_Pulse;
}

/**
  * 函    数：缓慢转到目标角度（每1°走一步，舵机不会“啪”地甩过去）
  * 参    数：Angle 目标角度，范围：0~180
  * 参    数：DurationMs 转动总时长，单位ms
  * 返 回 值：无
  * 注意事项：此函数内部有延时，执行期间主循环会被卡住
  */
void Servo_MoveTo(uint8_t Target, uint16_t DurationMs)
{
	int16_t Current = (int16_t)Servo_Angle;
	int16_t Delta;
	int16_t Step;
	uint16_t Steps;
	uint16_t DelayMs;
	uint16_t i;
	
	if (Target > SERVO_MAX_ANGLE) Target = SERVO_MAX_ANGLE;
	if ((int16_t)Target < SERVO_MIN_ANGLE) Target = SERVO_MIN_ANGLE;
	
	Delta = (int16_t)Target - Current;
	Steps = (uint16_t)((Delta > 0) ? Delta : -Delta);
	if (Steps == 0) return;										//已经到位，不用动
	
	Step = (Delta > 0) ? 1 : -1;
	DelayMs = DurationMs / Steps;								//每1°停多久
	if (DelayMs == 0) DelayMs = 1;
	
	for (i = 0; i < Steps; i ++)
	{
		Current += Step;
		Servo_SetAngle((uint8_t)Current);
		Delay_ms(DelayMs);
	}
}
