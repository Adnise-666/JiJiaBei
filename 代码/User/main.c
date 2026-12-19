#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "Servo.h"
#include "string.h"

/*
 * 舵机控制版（原直流电机版改成舵机版）
 *
 * 接线：舵机信号线→PA2(TIM2_CH3)，舵机电源→5V（建议外接，和板子共地）
 *
 * 串口指令（9600，数据包格式 "@指令\r\n"，注意大小写敏感）：
 *   @SERVO_90\r\n      转到 90°（0~180 之间任意角度）
 *   @SERVO_+10\r\n     在当前角度上增加 10°
 *   @SERVO_-10\r\n     在当前角度上减少 10°
 *   @SERVO_MID\r\n     回到中位 90°
 *   @SERVO_MIN\r\n     转到最小 0°
 *   @SERVO_MAX\r\n     转到最大 180°
 *   @SERVO_SWEEP\r\n   0°→180°→0° 自动扫一遍，最后回中位
 *   @PING\r\n          测试串口，回 PONG
 *
 * 应答：
 *   SERVO_OK xxx\r\n   指令执行成功，xxx 是当前角度（3位，补0）
 *   SERVO_SWEEP_OK\r\n 扫动完成
 *   ERROR_COMMAND\r\n  指令不认识或角度越界
 */

#define SERVO_SWEEP_STEP		5		//扫动时每次走几度
#define SERVO_SWEEP_STEP_MS		25		//每走一次停多少ms，越大转得越慢

/**
  * 函    数：刷新OLED上的角度和脉宽
  * 参    数：无
  * 返 回 值：无
  */
static void Servo_UpdateDisplay(void)
{
	OLED_ShowNum(2, 8, Servo_GetAngle(), 3);			//第2行第8列开始显示3位角度
	OLED_ShowNum(3, 8, Servo_GetPulse(), 4);			//第3行第8列开始显示4位脉宽
}

/**
  * 函    数：在第4行显示状态文字，不足16个字符用空格补齐
  * 参    数：Text 要显示的文字
  * 返 回 值：无
  * 注意事项：OLED没有清屏，必须补空格把上一次的长文字覆盖掉
  */
static void Servo_ShowStatus(char *Text)
{
	char Line[17];
	uint8_t i;
	
	for (i = 0; i < 16 && Text[i] != '\0'; i ++)
	{
		Line[i] = Text[i];
	}
	for (; i < 16; i ++)								//剩下的位置补空格
	{
		Line[i] = ' ';
	}
	Line[16] = '\0';
	
	OLED_ShowString(4, 1, Line);
}


static uint8_t Servo_ParseNumber(const char *Text, int16_t *Value)
{
	int32_t Result = 0;
	uint8_t Count = 0;
	
	while (*Text >= '0' && *Text <= '9')
	{
		Result = Result * 10 + (*Text - '0');
		if (Result > 999) return 0;			
		Text ++;
		Count ++;
	}
	
	if (*Text != '\0' || Count == 0) return 0;			
	
	*Value = (int16_t)Result;
	return 1;
}

static void Servo_Sweep(void)
{
	int16_t Angle;
	
	for (Angle = SERVO_MIN_ANGLE; Angle <= SERVO_MAX_ANGLE; Angle += SERVO_SWEEP_STEP)
	{
		Servo_SetAngle((uint8_t)Angle);
		Delay_ms(SERVO_SWEEP_STEP_MS);
	}
	for (Angle = SERVO_MAX_ANGLE; Angle >= SERVO_MIN_ANGLE; Angle -= SERVO_SWEEP_STEP)
	{
		Servo_SetAngle((uint8_t)Angle);
		Delay_ms(SERVO_SWEEP_STEP_MS);
	}
	
	Servo_SetAngle(SERVO_CENTER_ANGLE);					//扫完回中位
}

int main(void)
{
	char Packet[100];			//数据包副本，存放复制的指令
	uint8_t OK;					//本条指令是否执行成功
	uint8_t Ping;				//本条指令是不是PING
	
	/*初始化*/
	OLED_Init();
	Serial_Init();
	Servo_Init();				//上电后舵机停在中位90°
	
	/*静态显示*/
	OLED_ShowString(1, 1, "Servo PA2/TIM2");
	OLED_ShowString(2, 1, "Angle:");
	OLED_ShowString(3, 1, "Pulse:");
	OLED_ShowString(3, 12, "us");
	Servo_UpdateDisplay();
	Servo_ShowStatus("READY");
	
	/*想让舵机上电自动摆一遍，把下面三行取消注释即可*/
	//Servo_ShowStatus("SWEEPING");
	//Servo_Sweep();
	//Servo_ShowStatus("READY");
	
	while (1)
	{
		Delay_ms(1);
		if (Serial_RxFlag == 1)
		{
			strcpy(Packet, Serial_RxPacket);		//把数据复制出来
			Serial_RxFlag = 0;						//标志清零
			
			OK = 1;
			Ping = 0;
			
			if (strncmp(Packet, "SERVO_", 6) == 0)	//指令以SERVO_开头
			{
				char *Arg = &Packet[6];				//取出SERVO_后面的参数
				
				if (strcmp(Arg, "MID") == 0)				//回中位
				{
					Servo_SetAngle(SERVO_CENTER_ANGLE);
				}
				else if (strcmp(Arg, "MIN") == 0)			//转到最小角度
				{
					Servo_SetAngle(SERVO_MIN_ANGLE);
				}
				else if (strcmp(Arg, "MAX") == 0)			//转到最大角度
				{
					Servo_SetAngle(SERVO_MAX_ANGLE);
				}
				else if (Arg[0] == '+' || Arg[0] == '-')	//相对角度，如 +10 / -10
				{
					int16_t Delta;
					int16_t NewAngle;
					
					if (Servo_ParseNumber(&Arg[1], &Delta) && Delta <= SERVO_MAX_ANGLE)
					{
						NewAngle = (int16_t)Servo_GetAngle() + ((Arg[0] == '-') ? -Delta : Delta);
						if (NewAngle < SERVO_MIN_ANGLE) NewAngle = SERVO_MIN_ANGLE;
						if (NewAngle > SERVO_MAX_ANGLE) NewAngle = SERVO_MAX_ANGLE;
						Servo_SetAngle((uint8_t)NewAngle);
					}
					else
					{
						OK = 0;
					}
				}
				else										//绝对角度，如 90
				{
					int16_t Angle;
					
					if (Servo_ParseNumber(Arg, &Angle) && Angle <= SERVO_MAX_ANGLE)
					{
						Servo_SetAngle((uint8_t)Angle);
					}
					else
					{
						OK = 0;
					}
				}
			}
			else if (strcmp(Packet, "PING") == 0)			//串口连通性测试
			{
				Ping = 1;
			}
			else											//不认识的指令
			{
				OK = 0;
			}
			
			Servo_UpdateDisplay();					//呈现最新状态
			
			/*按执行结果回传*/
			if (OK == 0)
			{
				Serial_SendString("ERROR_COMMAND\r\n");
				Servo_ShowStatus("ERR CMD");
			}
			else if (Ping == 1)
			{
				Serial_SendString("PONG\r\n");
				Servo_ShowStatus("PONG");
			}
			else
			{
				Serial_SendString("SERVO_OK ");
				Serial_SendNumber(Servo_GetAngle(), 3);
				Serial_SendString("\r\n");
				Servo_ShowStatus("OK");
			}
		}
	}
}
