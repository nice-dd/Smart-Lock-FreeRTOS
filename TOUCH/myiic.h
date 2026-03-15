#ifndef _MYIIC_H_
#define _MYIIC_H_

#include "stm32f10x.h"

#include "sys.h"
#include "delay.h"

//IO·½ÏòÉèÖÃ
#define SDA_IN()  {GPIOC->CRL&=0X0FFFFFFF;GPIOC->CRL|=(u32)8<<28;}
#define SDA_OUT() {GPIOC->CRL&=0X0FFFFFFF;GPIOC->CRL|=(u32)3<<28;}


#define IIC_SCL   PCout(6)
#define IIC_SDA   PCout(7)
#define READ_SDA  PCin(7)


void IIC_Init(void);
void IIC_Start(void);
void IIC_Stop(void);
void IIC_Ack(void); 
void IIC_NAck(void); 
u8 IIC_Wait_Ack(void);
void IIC_Send_Byte(u8 data);
u8 IIC_Read_Byte(unsigned char ack);


#endif

