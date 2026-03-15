#ifndef __HC05_H_
#define __HC05_H_

#include "stm32f10x.h"


#define UART4_MAX_RX_LEN               20

#define HC05_USART         			   UART4
#define HC05_USART_PORT                GPIOC
#define HC05_USART_TX_PIN              GPIO_Pin_10
#define HC05_USART_RX_PIN              GPIO_Pin_11
#define HC05_USART_IRQn                UART4_IRQn
#define RCC_APBPeriph_HC05_USART       RCC_APB1Periph_UART4
#define RCC_APBPeriph_HC05_USART_PORT  RCC_APB2Periph_GPIOC

//#define HC05_USART         			   USART2
//#define HC05_USART_PORT                GPIOA
//#define HC05_USART_TX_PIN              GPIO_Pin_2
//#define HC05_USART_RX_PIN              GPIO_Pin_3

//#define HC05_USART_IRQn                USART2_IRQn
//#define RCC_APBPeriph_HC05_USART       RCC_APB1Periph_USART2
//#define RCC_APBPeriph_HC05_USART_PORT  RCC_APB2Periph_GPIOA



//#define HC05_USART         			   USART3
//#define HC05_USART_PORT                GPIOB
//#define HC05_USART_TX_PIN              GPIO_Pin_10
//#define HC05_USART_RX_PIN              GPIO_Pin_11

//#define HC05_USART_IRQn                USART3_IRQn
//#define RCC_APBPeriph_HC05_USART       RCC_APB1Periph_USART3
//#define RCC_APBPeriph_HC05_USART_PORT  RCC_APB2Periph_GPIOB


extern vu16 UART4_RX_STA;
extern u8 UART4_RX_BUF[UART4_MAX_RX_LEN];

void HC05_Usart_Init(u32 baud);
void HC05_SendStr(u8* data);
#endif
