#ifndef _AS608_H
#define _AS608_H
#include "stm32f10x.h"
#include <stdio.h>
#include <string.h>
#include "sys.h"
#include "usart.h"
#include "delay.h"
#include "usart2.h"
#include "as608.h"
#include "tim2.h"
#include "xpt2046.h"


/* 位段操作：单独读取某一位的引脚状态--读指纹模块状态引脚：直接读取或者写入相关寄存器 */
#define PS_Sta   PAin(6)  
/* 缓冲区：AS608的 缓冲区 CharBuffer1、CharBuffer2 的 BufferID 分别为 1h 和 2h，如果指定其他值，按照 CharBuffer2 处理 */
#define CharBuffer1 0x01
#define CharBuffer2 0x02

/* 搜索指纹结果 */
typedef struct{
	u16 pageID;   ///< 指纹ID
	u16 mathscore;///< 匹配得分
}SearchResult;

/* 模块系统参数 */
typedef struct{
	u16 PS_max;   ///< 指纹库最大容量
	u8  PS_level; ///< 安全等级
	u32 PS_addr;  ///< 32位设备地址
	u8  PS_size;  ///< 通讯数据包大小
	u8  PS_N;     ///< 波特率基数N
}SysPara;

void PS_StaGPIO_Init(void);
u8 PS_GetImage(void);
u8 PS_GenChar(u8 BufferID);
u8 PS_Match(void);
u8 PS_Search(u8 BufferID, u16 StartPage, u16 PageNum, SearchResult *p);
u8 PS_RegModel(void);
u8 PS_StoreChar(u8 BufferID, u16 pageID);
u8 PS_LoadChar(u8 BufferID, u16 pageID);
u8 PS_UpChar(u8 BufferID);
u8 PS_DownChar(u8 BufferID);
u8 PS_UpImage(void);
u8 PS_DownImage(void);
u8 PS_DeletChar(u16 PageID, u16 N);
u8 PS_Empty(void);
u8 PS_WriteReg(u8 RegNum, u8 DATA);
u8 PS_SetChipAddr(u32 PS_addr);
u8 PS_WriteNotepad(u8 NotePageNum, u8 *Byte32);
u8 PS_ReadNotepad(u8 NotePageNum, u8 *Byte32);
u8 PS_HighSpeedSearch(u8 BufferID, u16 StartPage, u16 PageNum, SearchResult *p);
u8 PS_ValidTempleteNum(u16 *ValidN);
const char *EnsureMessage(u8 ensure);
void ShowErrMessage(u8 ensure);

void Add_FR(void);///< 添加指纹
u8 press_FR(void);///< 指纹解锁

#endif







