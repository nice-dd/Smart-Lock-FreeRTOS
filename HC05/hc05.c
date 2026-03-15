#include "FreeRTOS.h"
#include "task.h"
#include "hc05.h"
#include "tim2.h"

vu16 UART4_RX_STA = 0;
u8 UART4_RX_BUF[UART4_MAX_RX_LEN];
//u8 UART4_RX_DMA_BUF[UART4_MAX_RX_LEN];      ///< DMA转运数据缓冲区
extern TaskHandle_t BluetoothTask_Handle;	 ///< 蓝牙解锁任务句柄

//static void Receive_DataPack(void)
//{
//	uint16_t i;
//	uint32_t buff_length;                  ///< 接收的数据长度
//	
//	DMA_Cmd(DMA2_Channel3, DISABLE);///< 暂时关闭dma，防止干扰，数据尚未处理
//    DMA_ClearFlag( DMA2_FLAG_TC3 );        ///< 清DMA标志位
//	buff_length = UART4_MAX_RX_LEN - DMA_GetCurrDataCounter(DMA2_Channel3);///< 获取接收到的数据长度 单位为字节
//	UART4_RX_STA = buff_length;                                                    ///< 获取数据长度
//	/* 处理DMA接收数据 */
//	for(i = 0; i < buff_length;i++)
//	{
//		UART4_RX_BUF[i] = UART4_RX_DMA_BUF[i];
//	}	
//    UART4_RX_BUF[i] = '\0';	
//	/* 重启DMA传输 */
//	DMA2_Channel3->CNDTR = UART4_MAX_RX_LEN;///< 重新赋值计数值，USART_RX_BUFF_SIZE必须大于等于最大可能接收到的数据帧数目    
//	DMA_Cmd(DMA2_Channel3, ENABLE);///< 此处应该在处理完数据再打开，如在 DataPack_Process() 打开      
//    /* 接收数据标志位 */
//	UART4_RX_STA |= 0x8000;///< (OS)给出信号 ，发送接收到新数据标志，供前台程序查询；标记接收完成，在 DataPack_Handle 处理
//}
/**
 * @brief 	串口4数据搬运DMA配置
 * @param 	
 * @return 	
 * @details 串口4对应DMA2、通道3;DMA
 * @see 	
 */
//static void USARTx_DMA_Rx_Config(void)
//{
//	DMA_InitTypeDef DMA_InitStructure;
//	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2,ENABLE);
//	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&UART4->DR);
//	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
//	DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
//	
//	DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)UART4_RX_DMA_BUF;
//	DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
//	DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;
//	
//	DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralSRC;
//	DMA_InitStructure.DMA_BufferSize         = UART4_MAX_RX_LEN;
//	
//	DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;
//	DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;
//	DMA_InitStructure.DMA_Priority           = DMA_Priority_VeryHigh;///< DMA通道优先级：中	
//	DMA_Init(DMA2_Channel3,&DMA_InitStructure);///< DMA2通道3
//	
//	DMA_ClearFlag(DMA2_FLAG_TC3);///< 清除DMA所有标志
//	
//	DMA_ITConfig(DMA2_Channel3, DMA_IT_TE, ENABLE);///< 开启DMA传输错误中断中断（这里可以开启溢满/半满中断）
//	DMA_Cmd(DMA2_Channel3,ENABLE);///< 使能DMA
//}

//void UART4_IRQHandler(void)
//{
//	u8 res;
//#if HC05_USART_DMA_RX
//	if(USART_GetITStatus(HC05_USART, USART_IT_IDLE) != RESET)
//	{
//		Receive_DataPack();	
//		USART_ReceiveData(HC05_USART);////< 清除空闲中断标志位 
//	}
//#else
//	if(USART_GetITStatus(HC05_USART, USART_IT_RXNE) != RESET)///< 串口接收中断
//	{
//		res = USART_ReceiveData(HC05_USART); ////< 清除接收中断标志位 
//		if((UART4_RX_STA & 0x8000) == 0)///<避免数据被覆盖
//		{	
//			if(UART4_RX_STA < UART4_MAX_RX_LEN - 2)
//			{
//				UART4_RX_BUF[UART4_RX_STA++] = res;
//			}
//			else 
//			{
//				UART4_RX_STA |= 0x8000;	
//			}
//		}		
//	}
//	else if(USART_GetITStatus(HC05_USART,USART_IT_IDLE) != RESET)///< 串口空闲中断
//	{
//		UART4_RX_STA |= 0x8000;///< (OS)给出信号 ，发送接收到新数据标志，供前台程序查询；
//		/* 清除标志位 */
//		HC05_USART->SR;
//        HC05_USART->DR;
//		printf("IDLE ISR\r\n");
//		/* 任务通知蓝牙认证任务 */
//		///vTaskNotifyGiveFromISR(BlueToothTask_Handle);
//	}
//#endif
//}

void UART4_IRQHandler(void)
{
	u8 res;	      
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	if(USART_GetITStatus(HC05_USART, USART_IT_RXNE) != RESET)//接收到数据  接收到数据标志位
	{	 
		res = USART_ReceiveData(HC05_USART);//读取数据寄存器中的值  如果读取了DR就自动清除标志位，没有读取就要手动清除
		if((UART4_RX_STA & (1<<15)) == 0)//USART2_RX_STA是接收完成状态标志位，接收完的一批数据,还没有被处理,则不再接收其他数据
		{ 
			if(UART4_RX_STA < UART4_MAX_RX_LEN)  UART4_RX_BUF[UART4_RX_STA++]=res;//记录接收到的值	
		}
	}
	else if(USART_GetFlagStatus(HC05_USART, USART_FLAG_IDLE) != RESET)
	{
		HC05_USART->SR;//读写清除标志位
        HC05_USART->DR;
		
		UART4_RX_BUF[UART4_RX_STA] = '\0';
        UART4_RX_STA |= 1<<15;
		
		/* 采用任务通知--通知蓝牙认证任务 */
		vTaskNotifyGiveFromISR(BluetoothTask_Handle, &xHigherPriorityTaskWoken);
		/* 必要时进行上下文切换：思考一下需不需要立即切换，还是等下一个周期 */
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}	
} 	
//void USART2_IRQHandler(void)
//{
//	u8 res;
//	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
//	
//	if(USART_GetITStatus(HC05_USART, USART_IT_RXNE) != RESET)
//	{ 
//		res = USART_ReceiveData(HC05_USART);
//		
//		//UART4_RX_BUF[UART4_RX_STA++] = res;
//		if((UART4_RX_STA & (1<<15))==0)	UART4_RX_BUF[UART4_RX_STA++] = res;
//		printf("UART4_RX_STA = %d\r\n",UART4_RX_STA);
//		printf("UART4_RX_BUF[%d] = %c\r\n", UART4_RX_STA - 1, UART4_RX_BUF[UART4_RX_STA-1]);

//	}
//	else if(USART_GetFlagStatus(HC05_USART, USART_FLAG_IDLE) != RESET)
//	{
//		HC05_USART->SR;//读写清除标志位
//        HC05_USART->DR;
//		
//		printf("IDLE ISR\r\n");
//		UART4_RX_BUF[UART4_RX_STA] = '\0';
//        UART4_RX_STA |= 1<<15;
//		
//		/* 采用任务通知--通知蓝牙认证任务 */
//		vTaskNotifyGiveFromISR(BlueToothTask_Handle, &xHigherPriorityTaskWoken);
//		/* 必要时进行上下文切换：思考一下需不需要立即切换，还是等下一个周期 */
//		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
//	}
//}
/**
 * @brief 	初始化蓝牙串口
 * @param 	baud 串口通信波特率
 * @return 	None
 * @details 
 * @see 	
 */
void HC05_Usart_Init(u32 baud)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef  NVIC_InitStructure;   
	
	
	RCC_APB1PeriphClockCmd(RCC_APBPeriph_HC05_USART, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APBPeriph_HC05_USART_PORT, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;///< 复用推挽输出
	GPIO_InitStructure.GPIO_Pin   = HC05_USART_TX_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(HC05_USART_PORT, &GPIO_InitStructure);//初始化TX引脚
	
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;///< 浮空输入
	GPIO_InitStructure.GPIO_Pin   = HC05_USART_RX_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(HC05_USART_PORT, &GPIO_InitStructure);//初始化RX引脚
	
	USART_InitStructure.USART_BaudRate            = baud;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;///< 无硬件控制流
	USART_InitStructure.USART_Mode				  = USART_Mode_Tx|USART_Mode_Rx;///< 收发一起
	USART_InitStructure.USART_Parity              = USART_Parity_No;///< 校验位0
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;///< 停止位1位
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;///< 数据位8位
	USART_Init(HC05_USART,&USART_InitStructure); ///< 初始化串口
	

    USART_ITConfig(HC05_USART, USART_IT_RXNE, ENABLE);
	USART_ITConfig(HC05_USART, USART_IT_IDLE, ENABLE);///< 开启串口空闲IDEL中断和接收中断

	USART_ClearFlag(HC05_USART,USART_FLAG_RXNE);	/* 在使用串口通信时，确保状态机的一致性非常重要。每当你开始新的数据传输之前，清除TC标志是一个良好的实践，确保接下来的发送是基于一个已知的、干净的状态。 */
	
	/* NVIC嵌套向量中断控制器配置 */	
	NVIC_InitStructure.NVIC_IRQChannel                   = HC05_USART_IRQn;///< HC05串口中断号
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;///< 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;///< 响应优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(HC05_USART, ENABLE);///< 使能串口
}




