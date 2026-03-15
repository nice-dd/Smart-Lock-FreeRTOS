#ifndef _USART2_H
#define _USART2_H




#define USE_USART_DMA_RX           		 	0
#define USART2_MAX_RX_LEN                   50

extern vu16 USART2_RX_STA;
extern u8 USART2_RX_BUF[USART2_MAX_RX_LEN];        ///< 串口接收数据缓冲区


/* AS608触摸感应引脚 */
#define AS608_WAK_PORT            		 	GPIOA
#define AS608_WAK_PIN             		 	GPIO_Pin_6
#define RCC_APB2Periph_AS608_WAK  		 	RCC_APB2Periph_GPIOA

/* AS608串口通信引脚 */
#define AS608_USARTx   				      	USART2
#define RCC_APB1Periph_AS608_USARTx       	RCC_APB1Periph_USART2
#define RCC_APB2Periph_AS608_USARTx_PORT  	RCC_APB2Periph_GPIOA
#define AS608_USARTx_IRQn                 	USART2_IRQn
#define AS608_USARTx_PORT                 	GPIOA
#define AS608_USARTx_PIN_TX               	GPIO_Pin_2
#define AS608_USARTx_PIN_RX               	GPIO_Pin_3

/* DMA接收数据 */
#if USE_USART_DMA_RX

#define RCC_AHBPeriph_DMA_AS608_USARTx  	RCC_AHBPeriph_DMA1
#define USART_DR_ADDRESS                    (uint32_t)(&USART2->DR)//DMA读取数据地址
#define USART_RX_DMA_CHANNEL                DMA1_Channel6
#define DMA_FLAG_TC                         DMA1_FLAG_TC6

static void Receive_DataPack(void);
static void USARTx_DMA_Rx_Config(void);

#endif

void AS608_Usart_Init(uint32_t baud);

#endif

