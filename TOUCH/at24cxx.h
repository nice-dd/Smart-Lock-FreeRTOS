#ifndef __AT24XXX_H
#define __AT24XXX_H

#include "stm32f10x.h"
#include "myiic.h"

#define AT24C01		127
#define AT24C02		255
#define AT24C04		511
#define AT24C08		1023
#define AT24C16		2047

#define AT24C32		4095
#define AT24C64	    8191
#define AT24C128	16383
#define AT24C256	32767  

#define EE_TYPE     AT24C02

void AT24CXX_Init(void);
u8 AT24CXX_ReadOneByte(u16 WriteAddr);
u32 AT24CXX_ReadLenByte(u16 ReadAddr, u8 Len);
void AT24CXX_WriteOneByte(u16 WriteAddr,u8 DataToWrite);
void AT24CXX_WriteLenByte(u16 WriteAddr,u32 DataToWrite,u8 Len);
u8 AT24CXX_Check(void);
#endif
