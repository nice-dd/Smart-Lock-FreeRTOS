#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdio.h>

#define DEBUG_USARTx         			   USART3
#define DEBUG_USARTx_PORT                  GPIOB
#define DEBUG_USARTx_PIN_TX                GPIO_Pin_10
#define DEBUG_USARTx_PIN_RX                GPIO_Pin_11

#define DEBUG_USARTx_IRQn                  USART3_IRQn
#define RCC_APBPeriph_DEBUG_USARTx         RCC_APB1Periph_USART3
#define RCC_APBPeriph_DEBUG_USARTx_PORT    RCC_APB2Periph_GPIOB



//#define DEBUG_USARTx         			 USART2
//#define DEBUG_USARTx_PORT                GPIOA
//#define DEBUG_USARTx_PIN_TX              GPIO_Pin_2
//#define DEBUG_USARTx_PIN_RX              GPIO_Pin_3

//#define DEBUG_USARTx_IRQn                  USART2_IRQn
//#define RCC_APBPeriph_DEBUG_USARTx         RCC_APB1Periph_USART2
//#define RCC_APBPeriph_DEBUG_USARTx_PORT    RCC_APB2Periph_GPIOA


void USART_PrintInit(uint32_t baud);

#endif   
