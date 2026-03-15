#include "key.h"
#include "FreeRTOS.h"
#include "task.h"
extern TaskHandle_t FingerAddTask_Handle;
extern TaskHandle_t ChangePasswordTask_Handle;

//中断服务函数
void EXTI3_IRQHandler(void)///< 唤醒添加指纹任务
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	//判断是否真正进入中断 stm32f10x_rcc.h
	if(EXTI_GetITStatus(EXTI_Line3) != RESET)
	{
		//中断标志位清除	
		EXTI_ClearITPendingBit(EXTI_Line3);
		//执行中断服务函数 即具体要干什么
		/* 采用任务通知--通知蓝牙认证任务 */
		vTaskNotifyGiveFromISR(FingerAddTask_Handle, &xHigherPriorityTaskWoken);
		/* 必要时进行上下文切换：思考一下需不需要立即切换，还是等下一个周期 */
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}	
}

void EXTI4_IRQHandler(void)///< 唤醒修改密码任务
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	//判断是否真正进入中断 stm32f10x_rcc.h
	if(EXTI_GetITStatus(EXTI_Line4) != RESET)
	{
		//中断标志位清除	
		EXTI_ClearITPendingBit(EXTI_Line4);
		//执行中断服务函数 即具体要干什么
		/* 采用任务通知--通知蓝牙认证任务 */
		vTaskNotifyGiveFromISR(ChangePasswordTask_Handle, &xHigherPriorityTaskWoken);
		/* 必要时进行上下文切换：思考一下需不需要立即切换，还是等下一个周期 */
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}	
}


void EXTI_Key_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructrue;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	//初始化EXIT 选择好输入线
	//开启时钟 AFIO控制EXIT
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
	//输入线3
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOE, GPIO_PinSource3);
	EXTI_InitStructrue.EXTI_Line = EXTI_Line3;
	EXTI_InitStructrue.EXTI_LineCmd = ENABLE;
	EXTI_InitStructrue.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructrue.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_Init(&EXTI_InitStructrue);
	//输入线4
	GPIO_EXTILineConfig(GPIO_PortSourceGPIOE, GPIO_PinSource4);
	EXTI_InitStructrue.EXTI_Line = EXTI_Line4;
	EXTI_InitStructrue.EXTI_LineCmd = ENABLE;
	EXTI_InitStructrue.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructrue.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_Init(&EXTI_InitStructrue);
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5; 
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; 
	NVIC_Init(&NVIC_InitStructure);
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5; 
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; 
	NVIC_Init(&NVIC_InitStructure);
}
