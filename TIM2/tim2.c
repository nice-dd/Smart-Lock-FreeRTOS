#include "tim2.h"
#include "as608.h"
#include "hc05.h"
#include "usart2.h"

//extern vu16 USART2_RX_STA;

/**
* @brief   TIM2中断服务函数
* @param   None		
* @return  None
* @details 
* @see 
*/
void TIM2_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{
		printf("定时器2强制标志接收完成!\r\n");
		UART4_RX_STA |= 1<<15;
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);///< 清除TIM2更新中断标志    
		TIM_Cmd(TIM2, DISABLE);                    ///< 关闭TIM2
	}
}
/**
* @brief   用于串口2接收计时，超过100ms未接收到数据就产生中断，强制接收完成
* @param   arr：自动重装值、psc：时钟预分频数		
* @return  None
* @details 
* @see 
*/
void TIM2_Init(u16 arr, u16 psc)
{
	NVIC_InitTypeDef NVIC_InitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;      ///< 只有用到定时器输入相关才会用到：设置采样频率与时钟频率的关系：不同参数代表以不同采样频率对输入信号进行采样，当连续采样到N(滤波带宽)次个有效电平时，认为一次有效的输入电平。
	TIM_TimeBaseInitStructure.TIM_CounterMode   = TIM_CounterMode_Up;///< 计数模式:向上计数
	TIM_TimeBaseInitStructure.TIM_Period  		= arr;	             ///< 自动重装载器值
	TIM_TimeBaseInitStructure.TIM_Prescaler     = psc;               ///< 预分频器值
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	TIM_ClearFlag(TIM2,TIM_FLAG_Update);
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);              			///< 开启TIM2更新中断
	/* 配置NVIC */
	NVIC_InitStructure.NVIC_IRQChannel                   = TIM2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	TIM_Cmd(TIM2, DISABLE);      								    ///< 关闭定时器2
}

