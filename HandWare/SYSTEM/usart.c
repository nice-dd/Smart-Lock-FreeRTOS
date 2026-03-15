#include "usart.h"
/**  
  ******************************************************************************
  * @file      Project/STM32F10x_StdPeriph_Template/usart.c 
  * @brief     实现串口打印功能
  * @details   注意主机模式:
  *			   1、使用微库，使用微库替代C标准库，避免了开启半主机模式，
  *					微库和C标准库的区别见上述分析，总结微库相较于C标准库就是缩小了代码量，
  *					更适用于内存较小的嵌入式系统。使用微库需要自己实现输入、输出函数，
  *					是因为不能通过PC端口进行输入输出。（或者，如果使用了微库的输入、输出函数）
  *			   2、还是使用C标准库，因为keil使用标准C库，会默认开启半主机模式，
  *                 半主机模式库里面有fputc和fgetc弱实现(会处理某个中断)，
  *					而当您重新定义fputc和fgetc，系统就会按半主机流程调用您的fputc，
  *                 会导致那个中断没被处理最终程序卡住，无法运行，因此在用标准库重定向fputc的时候，
  *                 一定主动声明禁用ARM芯片的半主机模式，然后使用自己的一套逻辑来输出，不采用半主机的流程来输出。		 
  * @author    Zhou Dan
  * @data      2024-12-19
  * @version   V1.0.0
  * @copyright   
  *******************************************************************************
  */
  
/* 这行指令用于告知编译器不要链接任何使用半主机（semihosting）功能的库。这意味着程序将不依赖于主机系统提供的输入输出功能，而是完全在微控制器硬件上独立运行。
半主机函数通常用于调试和开发环境中，允许嵌入式程序与主机通信，但在最终的嵌入式代码中，不应该使用这些函数。 */

//#pragma import(__use_no_semihosting)//确保没有从C库链接使用半主机的函数
//void _sys_exit(int x)
//{
//	x = x;
//}
//typedef struct __FILE
//{
//	int handle;
//}FILE;

//FILE __stdin;
//FILE __stdout;

/**
* @brief Initialize the serial port printing function
* @param uint32_t baud:
* @return None
*/
void USART_PrintInit(uint32_t baud)
{
	RCC_APB1PeriphClockCmd(RCC_APBPeriph_DEBUG_USARTx, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APBPeriph_DEBUG_USARTx_PORT,  ENABLE);
	
	/* 	TX-GPIOA9 复用推挽输出          RX-GPIOA10上拉输入 GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;///< 将USART Tx的GPIO配置为推挽复用模式
	GPIO_InitStructure.GPIO_Pin   = DEBUG_USARTx_PIN_TX;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(DEBUG_USARTx_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;//GPIO_Mode_IPU;//  ///< 将USART Rx的GPIO配置为浮空输入模式
	GPIO_InitStructure.GPIO_Pin   = DEBUG_USARTx_PIN_RX;
	GPIO_Init(DEBUG_USARTx_PORT, &GPIO_InitStructure);
	/* 串口结构体初始化 */
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate            = baud;						   ///<配置波特率
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;///<配置硬件流控制
	USART_InitStructure.USART_Mode 				  = USART_Mode_Rx | USART_Mode_Tx; ///<配置工作模式，收发一起
	USART_InitStructure.USART_Parity              = USART_Parity_No;               ///<配置校验位
	USART_InitStructure.USART_StopBits            = USART_StopBits_1;              ///<配置停止位
	USART_InitStructure.USART_WordLength          = USART_WordLength_8b;           ///<配置帧数据字长
	USART_Init(DEBUG_USARTx, &USART_InitStructure);
	
	/*使能串口*/
	USART_Cmd(DEBUG_USARTx, ENABLE);
}

/**
* @brief 重定义fputc函数
* @param 
* @return 
* @details 
* @see 
*/
int fputc(int ch, FILE *f){
	//当发送数据寄存器为空时，TXE置1，跳出循环，可以往数据寄存器写入数据
	//while((DEBUG_USARTx->SR & 0x40) == 0);
	while(USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET);
	//发送下一帧数据
	//DEBUG_USARTx->DR = (u8)ch;
	USART_SendData(DEBUG_USARTx, (u8)ch);
	return ch;
}
int fgetc(FILE *f)
{
	while(USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_RXNE) == RESET);
	return (int)USART_ReceiveData(DEBUG_USARTx);
}
/*循环的条件是核心：
第一种实现检查 TXE 位为 1，使得在发送可用时重复写入同一个字符，逻辑不当并可能导致错误。
循环条件：(DEBUG_USARTx->SR & 0x40) == 1 表示当 TXE 位为 1 时进入循环。
问题：这意味着只有在可以发送时，才会进入循环。如果 TXE 位为 1，代码会持续尝试发送数据，而不考虑实际上是否应该发送新的字符。
在这种情况下，程序可能会死循环，因为它会持续不断地把同一个字符 ch 发送到数据寄存器。*/
//int fputc(int ch, FILE *f){
//	while((DEBUG_USARTx->SR & 0x40) == 1)//当发送数据寄存器为空时，TXE置1，当USATR1->SR置1，并且TXE = 1 表示发送完成
//		DEBUG_USARTx->DR = (u8)ch;//发送下一帧数据
//	return ch;
//}




