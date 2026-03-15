#include "wdog.h"


/**
 * @brief 	独立看门狗时间配置函数
 * @param 	IWDGTime: 0 ---- 0x0FFF
 *                    独立看门狗时间设置,单位为ms,IWDGTime = 1000 大约就是一秒的
 *                    时间，这里没有结合TIM5测得实际LSI频率，只是为了操作方便取了
 *                    一个估计值超过IWDGTime不进行喂狗的话系统将会复位。
 *			          LSI = 34000左右
 * @return 	返回值:无
 */
void vIWdg_Init(uint32_t ulIWDGTime) 
{
	/* 使能LSI */
	RCC_LSICmd(ENABLE);
	/* 等待直到LSI就绪 */
	while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET){}
	//  使能预分频寄存器PR和重装载寄存器RLR可写
	IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
	
	// 设置预分频器值：32分频
	IWDG_SetPrescaler(IWDG_Prescaler_32);
	
	// 设置重装载寄存器值
    IWDG_SetReload(ulIWDGTime);
	
    // 把重装载寄存器的值放到计数器中--重载IWDG计数
    IWDG_ReloadCounter();

    // 使能 IWDG
    IWDG_Enable();
}

/**
 * @brief 	喂狗函数
 * @param 	
 * @return 	
 * @details 
 * @see 	
 */
void IWDG_Feed(void)
{
	IWDG_ReloadCounter();
}


#define WWDG_CNT 0X7F
/**
 * @brief 	窗口喂狗函数
 * @param 	
 * @return 	
 * @details 
 * @see 	
 */
void vWWDG_Init(uint8_t tr, uint8_t wr, uint32_t prv)
{
    // 开启 WWDG 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_WWDG, ENABLE);

    // 设置递减计数器的值
    WWDG_SetCounter(tr);
	/* 
	   窗口看门狗分频设置：
	   比如选择WWDG_Prescaler_8
	   (PCLK1 (42MHz)/4096)/8 = 1281 Hz (~780 us)  
	*/
    WWDG_SetPrescaler(prv);
	/* 
	 设置窗口值是ucWreg，用户必须在小于ucWreg且大于0x40时刷新计数
	 器，要不会造成系统复位。
	*/
    WWDG_SetWindowValue(wr);
	/* 
	 使能WWDG，设置计数器
	 比如设置ucTreg=127 8分频时，那么溢出时间就是= ~780 us * 64 = 49.92 ms 
	 窗口看门狗的刷新时间段是: ~780 * (127-80) = 36.6ms < 刷新窗口看门狗 < ~780 * 64 = 49.9ms
	*/
    WWDG_Enable(WWDG_CNT);

    // 清除EWI中断标志 
    WWDG_ClearFlag();
    // 配置WWDG中断优先级
    WWDG_NVIC_Config();
    // 开WWDG EW中断
    WWDG_EnableIT();
}

// WWDG 中断优先级初始化
static void WWDG_NVIC_Config(void)
{
    NVIC_InitTypeDef   NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = WWDG_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void WWDG_IRQHandler(void)
{
    // 清除中断标志位
    WWDG_ClearFlag();
    //真正使用的时候，这里应该是做最重要的事情
}

