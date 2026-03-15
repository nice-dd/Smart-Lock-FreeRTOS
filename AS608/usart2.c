#include "stm32f10x.h"                  // Device header
#include "usart2.h"
#include "FreeRTOS.h"
#include "task.h"
#include "display.h"
#include "xpt2046.h"
vu16 USART2_RX_STA = 0;
//u8 USART2_TX_FLAG = 0;					    ///< USART2发送标志，启动发送时置1
//u8 USART2_TX_BUF[USART2_MAX_TX_LEN];          ///< 发送缓冲,最大USART2_MAX_TX_LEN字节
u8 USART2_RX_BUF[USART2_MAX_RX_LEN];            ///< 串口接收数据缓冲区
extern TaskHandle_t JudgeStrTask_Handle;    ///< 数据解析任务句柄

//u8 witchbuf = 0;                  		    ///< 标记当前使用的是哪个缓冲区,0：使用USART2_RX_BUF_1；1：使用USART2_RX_BUF_2
//u8 USART2_RX_FLAG = 0;					    ///< USART2接收标志，启动接收时置1
//u8 USART2_RX_DMA_BUF[USART2_MAX_RX_LEN];      ///< DMA转运数据缓冲区
/************************************************************
  * @brief   Receive_DataPack
  * @param   NULL
  * @return  NULL
  * @author  Zhou Dan
  * @github  
  * @date    2024-xx-xx
  * @version v1.0
  * @note    处理buf中接收到的数据
  ***********************************************************/
//#if USE_USART_DMA_RX
//static void Receive_DataPack(void)
//{
//	uint16_t i;
//	uint32_t buff_length;                  ///< 接收的数据长度
//	
//	DMA_Cmd(USART_RX_DMA_CHANNEL, DISABLE);///< 暂时关闭dma，防止干扰，数据尚未处理
//	DMA_ClearFlag( DMA1_FLAG_TC6 );        ///< 清DMA标志位
//	buff_length = USART2_MAX_RX_LEN - DMA_GetCurrDataCounter(USART_RX_DMA_CHANNEL);///< 获取接收到的数据长度 单位为字节
//	USART2_RX_STA = buff_length;                                                    ///< 获取数据长度
//	/* 处理DMA接收数据 */
//	for(i = 0; i < buff_length;i++)
//	{
//		USART2_RX_BUF[i] = USART2_RX_DMA_BUF[i];
//	}
//    USART2_RX_BUF[i] = '\0';	
//	/* 重启DMA传输 */
//	USART_RX_DMA_CHANNEL->CNDTR = USART2_MAX_RX_LEN; ///< 重新赋值计数值，USART_RX_BUFF_SIZE必须大于等于最大可能接收到的数据帧数目    
//	DMA_Cmd(USART_RX_DMA_CHANNEL, ENABLE);           ///< 此处应该在处理完数据再打开，如在 DataPack_Process() 打开      
//    /* 接收数据标志位 */
//	USART2_RX_STA |= 0x8000;                          ///< (OS)给出信号 ，发送接收到新数据标志，供前台程序查询；标记接收完成，在 DataPack_Handle 处理
//    
//	//printf("USART2_RX_STA = %x \r\n", USART2_RX_STA);
//	/* DMA开启，等待数据。注意，如果中断发送数据帧的速率很快，MCU来不及处理此次接收到的数据，
//    中断又发来数据的话，这里不能开启，否则数据会被覆盖。
//	有2种方式解决：
//	
//    1. 在重新开启接收DMA通道之前，将Rx_Buf缓冲区里面的数据复制到另外一个数组中，
//    然后再开启DMA，然后马上处理复制出来的数据。
//	
//    2. 建立双缓冲，重新配置DMA_MemoryBaseAddr的缓冲区地址，那么下次接收到的数据就会
//    保存到新的缓冲区中，不至于被覆盖。*/
//}
///************************************************************
//  * @brief   USARTx_DMA_Rx_Config
//  * @param   NULL
//  * @return  NULL
//  * @author  Zhou Dan
//  * @github  
//  * @date    2024-xx-xx
//  * @version v1.0
//  * @note    DMA转运USART2接收数据寄存器中的数据
//  ***********************************************************/
//static void USARTx_DMA_Rx_Config(void)
//{
//	DMA_InitTypeDef DMA_InitStructure;
//	/*USART2与DAM之间的数据传输 */
//	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA_AS608_USARTx, ENABLE);         ///< 开启DMA时钟

//	DMA_InitStructure.DMA_PeripheralBaseAddr = USART_DR_ADDRESS;           ///< 外设DMA源地址：串口数据寄存器地址
//	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;///< 外设数据单位	
//	DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;  ///< 外设地址不增	  	

//	DMA_InitStructure.DMA_MemoryBaseAddr     = (uint32_t)USART2_RX_DMA_BUF;///< 内存地址(要传输的变量的指针)	
//	DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;    ///< 内存数据单位	 	
//	DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;       ///< 内存地址自增	

//	DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralSRC;      ///< 传输方向：确定外设是源地址还是目的地址	
//	DMA_InitStructure.DMA_BufferSize         = USART2_MAX_RX_LEN;          ///< 传输大小	  
//	
//	DMA_InitStructure.DMA_Mode               = DMA_Mode_Circular;		   ///< DMA模式，循环模式	
//	DMA_InitStructure.DMA_M2M                = DMA_M2M_Disable;            ///< 1-软件触发 0-硬件触发  
//    DMA_InitStructure.DMA_Priority           = DMA_Priority_VeryHigh;      ///< DMA通道优先级：中	
//	DMA_Init(USART_RX_DMA_CHANNEL, &DMA_InitStructure);                    ///< 初始化DMA通道	
//	
//	DMA_ClearFlag(DMA_FLAG_TC);                                            ///< 清除DMA所有标志
//	
//	DMA_ITConfig(USART_RX_DMA_CHANNEL, DMA_IT_TE, ENABLE);                 ///< 开启DMA传输错误中断中断（这里可以开启溢满/半满中断）
//	
//	DMA_Cmd(USART_RX_DMA_CHANNEL,ENABLE);                                  ///< 使能DMA
//}
//#endif

/************************************************************
  * @brief   USART2_IRQHandler
  * @param   NULL
  * @return  NULL
  * @author  Zhou Dan
  * @github  
  * @date    2024-xx-xx
  * @version v1.0
  * @note    串口空闲函数中断处理：空闲中断来临表示此轮DMA传输数据完成，处理数据
  ***********************************************************/
//void USART2_IRQHandler(void)
//{
//	u8 res;
//#if USE_USART_DMA_RX
//	if(USART_GetITStatus(AS608_USARTx,USART_IT_IDLE) != RESET)
//	{	
//		Receive_DataPack();///< 1帧数据传输完成产生空闲中断
//		USART_ReceiveData( AS608_USARTx );////< 清除空闲中断标志位
//	}	
//#else
//	if(USART_GetITStatus(AS608_USARTx, USART_IT_ORE) != RESET)///< 串口溢出标志位
//	{
//		 USART_GetFlagStatus(AS608_USARTx, USART_IT_ORE);
//		 USART_ReceiveData(AS608_USARTx);
//	}
//    if(USART_GetITStatus(AS608_USARTx,USART_IT_RXNE) != RESET)///< 串口接收到一个字节的数据
//	{
//		/* 读取数据寄存器获取数据，并且可以清除标志位 */
//		res = USART_ReceiveData(AS608_USARTx);     
//		/* 是否完成一帧数据接收 USART2_RX_STA最高位标志完成一帧数据的接收*/
//		if((USART2_RX_STA & (1<<15)) == 0)				     
//		{
//			if(USART2_RX_STA < USART2_MAX_RX_LEN)
//			{
//				/* 计数器2清空：因为计数到100ms就会触发中断，表明100ms内没有数据，这一帧数据接收结束 */
//				TIM_SetCounter(TIM2,0);	
//				/* 表示新的一帧数据 */
//			    if(USART2_RX_STA == 0) 
//				{
//					TIM_Cmd(TIM2,ENABLE);					  ///< 每一帧数据开始时使能定时器2
//				}
//				/* 数据保存至缓冲区 */
//				USART2_RX_BUF[USART2_RX_STA++] = res;
////				printf("USART2_RX_STA = 0x%x\r\n",USART2_RX_STA);
////				printf("0x%x\r\n",res);
//			}
//			else USART2_RX_STA |= 1<<15;				     ///< 超过了最大接收数据量强制标记接收完成 
//		}
//	}
//#endif
//}
/* 串口接收中断结合串口空闲中断--判断一帧数据接收完毕 */
void USART2_IRQHandler(void)
{
	u8 res;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	if(USART_GetITStatus(AS608_USARTx, USART_IT_RXNE) != RESET)///< 接收每一字节数据
	{
		res = USART_ReceiveData(AS608_USARTx);
		if((USART2_RX_STA & (1<<15))==0)	USART2_RX_BUF[USART2_RX_STA++] = res;
	}
	else if(USART_GetFlagStatus(AS608_USARTx, USART_FLAG_IDLE) != RESET)///< 串口空闲中断--判断一帧数据接收完毕
//	if(USART_GetITStatus(AS608_USARTx, USART_IT_IDLE) != RESET)
	{
		AS608_USARTx->SR;//读写清除标志位
        AS608_USARTx->DR;
       
		USART2_RX_BUF[USART2_RX_STA] = '\0';
		USART2_RX_STA |= 1<<15;
		/* 采用任务通知--通知数据解析任务 */
		vTaskNotifyGiveFromISR(JudgeStrTask_Handle,  &xHigherPriorityTaskWoken);
		/* 必要时进行上下文切换 */
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		
//		USART_ClearITPendingBit(AS608_USARTx, USART_IT_IDLE);
//		USART_ReceiveData(AS608_USARTx);

	}
}

/************************************************************
  * @brief   AS608_Usart_Init
  * @param   uint32_t baud
  * @return  NULL
  * @author  Zhou Dan
  * @github  
  * @date    2024-xx-xx
  * @version v1.0
  * @note    初始化AS608串口通信
  ***********************************************************/
void AS608_Usart_Init(uint32_t baud)
{
	GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	/* 开启时钟 */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_AS608_USARTx, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AS608_USARTx_PORT, ENABLE);
	
	/* 串口引脚初始化 */ 
	GPIO_InitStructure.GPIO_Mode  =  GPIO_Mode_AF_PP;    ///< 将USART_Tx的GPIO配置为推挽复用模式：推挽输出高低电平都有效果
	GPIO_InitStructure.GPIO_Pin   =  AS608_USARTx_PIN_TX;///< PA2->TX
	GPIO_InitStructure.GPIO_Speed =  GPIO_Speed_50MHz;
	GPIO_Init(AS608_USARTx_PORT, &GPIO_InitStructure);
    
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING; //GPIO_Mode_IPU;         ///< 将USART_Rx的GPIO配置为浮空输入模式：检测传入的高低电平
	GPIO_InitStructure.GPIO_Pin   =  AS608_USARTx_PIN_RX;   ///< PA3->RX
	GPIO_Init(AS608_USARTx_PORT, &GPIO_InitStructure);
	
	/* 串口结构体初始化 */
	USART_InitStructure.USART_BaudRate            = baud;                          ///<波特率
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;///<配置硬件流控制
	USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx; ///<配置工作模式，收发一起
	USART_InitStructure.USART_Parity              = USART_Parity_No;			   ///<配置校验位
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;              ///<配置停止位
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;           ///<配置帧数据字长
	USART_Init(AS608_USARTx, &USART_InitStructure);
	
/* 使能串口空闲接收中断 + DMA转运数据*/	
#if USE_USART_DMA_RX 

	USART_ITConfig(AS608_USARTx, USART_IT_IDLE, ENABLE);///< 开启串口空闲IDEL中断
	USART_DMACmd(AS608_USARTx, USART_DMAReq_Rx, ENABLE);///< 开启串口DMA接收 
	USARTx_DMA_Rx_Config();								///< 初始化DMA配置
	
#else
    USART_ITConfig(AS608_USARTx, USART_IT_RXNE, ENABLE);///< 使能串口 接收中断
	USART_ITConfig(AS608_USARTx, USART_IT_IDLE, ENABLE);
#endif	
	USART_ClearFlag(AS608_USARTx,USART_FLAG_RXNE);	/* 在使用串口通信时，确保状态机的一致性非常重要。每当你开始新的数据传输之前，清除TC标志是一个良好的实践，确保接下来的发送是基于一个已知的、干净的状态。 */
	/* NVIC嵌套向量中断控制器配置 */	
	NVIC_InitStructure.NVIC_IRQChannel                   = AS608_USARTx_IRQn;///< AS608串口中断号
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;                ///< 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;				 ///< 响应优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(AS608_USARTx, ENABLE); 
}
