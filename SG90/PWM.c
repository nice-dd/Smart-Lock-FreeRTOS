#include "stm32f10x.h"                  // Device header
#include "PWM.h" 
extern u8 flag;

void PWM_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);//开启TIM2时钟
	//GPIO TIM1_CH2复用到了PA1引脚
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//开启GPIO时钟
	//选择时基单元的时钟源，默认内部时钟 
	TIM_InternalClockConfig(TIM2);
	
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;//复用推挽输出：因为引脚的输出控制权在TIM2上，不在GPIO上
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	//配置时基单元
	
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1;//输入时钟源滤波
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up;//配置计数模式
	TIM_TimeBaseInitStructure.TIM_Period=20000 - 1;//配置ARR
	TIM_TimeBaseInitStructure.TIM_Prescaler=72 - 1;//配置PSC//频率50Hz
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter=0;//重复计数器 高级定时器才有
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	//配置输出比较单元
	
	//TIM_OCStructInit(&TIM_OCInitStructure);//给结构体赋初始值，下面再更改想改的值
	
	TIM_OCInitStructure.TIM_OCMode=TIM_OCMode_PWM1;//PWM模式1
	TIM_OCInitStructure.TIM_OCPolarity=TIM_OCPolarity_High;//极性选择
	TIM_OCInitStructure.TIM_OutputState=TIM_OutputState_Enable;//输出使能
	TIM_OCInitStructure.TIM_Pulse=0;//设置CCR寄存器值0x0000 and 0xFFFF 
	
	//TIM_OCInitStruct.TIM_OCIdleState=//高级定时器
	//TIM_OCInitStruct.TIM_OCNIdleState//高级定时器
	//TIM_OCInitStruct.TIM_OCNPolarity//高级定时器
	//TIM_OCInitStruct.TIM_OutputNState//高级定时器
	
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);//通道初始化
	TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);  //使能预装寄存器
	//运行控制：开启
	TIM_Cmd(TIM2, ENABLE);//使能定时器 
}

void PWM_SetCompare2(uint16_t Compare)//设置CCR寄存器的值，改变占空比 可以呈现呼吸灯的效应
{
	
	TIM_SetCompare2(TIM2, Compare);
}

void Servo_SetAngle(float Angle)//角度与CCR之间的转换
{
	PWM_SetCompare2(Angle/180*2000+500);//角度是0~180的范围，CCR是500~2500的范围
}

