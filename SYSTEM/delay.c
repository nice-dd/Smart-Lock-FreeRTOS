#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"

extern void xPortSysTickHandler(void);

#define  OS   0

static u8  fac_us = 72;///< us延时倍数
//static u32 fac_ms = 72000;///< ms延时倍数


/* systick中断服务函数,使用os时用到 */
extern void SysTick_Handler(void)
{	
	/* OS开始跑了,才执行正常的调度处理 */
	if(xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
	{
		xPortSysTickHandler();	
	}
}

///**
//* @brief   systick定时器初始化 /* systick的初始化会在port.c中，vPortSetupTimerInterrupt函数中实现 */
//* @param   None
//* @return  None
//* @details a full description of what the function does
//* @see     a reference to another function
//*/
void systick_init(void){
	u32 reload;
	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);
	fac_us = SystemCoreClock/1000000;///< us延时倍数（不管有没有os都需要）SystemCoreClock系统时钟频率
//	fac_ms = SystemCoreClock/1000;
	
	reload = SystemCoreClock/1000;
	
#if OS 
	reload = SystemCoreClock/1000000;//将其转换为以MHz为单位的时钟频率。这意味着reload现在表示系统的处理器频率（以 MHz 为单位）
	reload *= 1000000/configTICK_RATE_HZ;//计算需要多少us 
	
	fac_ms = 1000/configTICK_RATE_HZ;
#endif
	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;///< TICKINT代表定时器中断使能位
	SysTick->LOAD  = reload;
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;///< 使能systick定时器
}

/**
* @brief systick实现微秒级的延时
* @param 
* @return None
* @details a full description of what the function does
* @see a reference to another function
*/
void delay_us(u32 nus){
	u32 ticks;
	u32 told, tnow,tcnt = 0;
	u32 reload = SysTick->LOAD;
    ticks = nus * fac_us;
	told = SysTick->VAL;
	while(1){
		tnow = SysTick->VAL;
		if(tnow != told)
		{	 
			if(tnow < told) tcnt += told - tnow;///< SYSTICK是一个递减的计数器
			else tcnt += reload - tnow + told;
			told = tnow;						///< 
			if(tcnt >= ticks) break;			///< 时间超过/等于要延迟的时间,则退出.
	
		}	
	}
}

/**
* @brief systick实现毫秒级的延时
* @param 
* @return None
* @details a full description of what the function does
* @see a reference to another function
*/
void delay_ms(u32 nms){
	u32 i;
	for(i = 0; i < nms; i++) delay_us(1000);
}
