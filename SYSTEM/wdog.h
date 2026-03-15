#ifndef _WDOG_H_
#define _WDOG_H_

#include "stm32f10x.h"                  // Device header


void vIWdg_Init(uint32_t ulIWDGTime);
void IWDG_Feed(void);
static void WWDG_NVIC_Config(void);
void vWWDG_Init(uint8_t tr, uint8_t wr, uint32_t prv);


#endif
