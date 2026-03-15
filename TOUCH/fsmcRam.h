#ifndef __FSMCRAM_H
#define __FSMCRAM_H



#include "stm32f10x.h"
#include "sys.h"
#include "delay.h"

//ILI9341开发流程
//1、FSMC模拟8080时序建立通信连接
//2、如何进行访问：通过访问地址，自动启动发送数据读取数据
extern u16 POINT_COLOR;
extern u16 BACK_COLOR;  



/**@struct _lcd_dev
 * @brief  LCD相关参数
 * @details 
 */
typedef struct{
	u16 width;   	///<   宽
	u16 height;  	///<   高
	u16 id;		 	///<   ID
	u8  direction;	///<   扫描方向
	u16 wramcmd;	///<   写帧内存指令
	u16 rramcmd;	///<   读帧内存指令
	u16 setxcmd;	///<   设置行地址指令
	u16 setycmd;	///<   设置列地址指令
}_lcd_dev;
/**@struct LCD_TypeDef
 * @brief  LCD指令和数据区分
 * @details 
 */
typedef struct{
	vu16 LCD_REG;///<  指令
	vu16 LCD_RAM;///<  数据
}LCD_TypeDef;

#define LED					  0	  ///< 背光控制引脚
#define LCD_LED 			  PBout(LED)
//FSMC模拟8080时序：以地址线充当RS线(命令/数据) RS=1:数据  RS=0:命令
//使用的是FSMC模块1的bank1的NOR/PSRAM 4 -- 地址区间位于：0x6C00 0000 - 0x6FFF FFFF(以A10作为RS信号线)--硬件片选信号连接在NE4上，RS信号连接在FSMC A10地址线上(注意:地址线从A0开始的)
//并且外部使用16位模式时，注意设置时STM32内部地址需要右移一位对齐! 
#define LCD_BASE  ((u32)(0x6C000000 | 0x000007FE))
#define LCD       ((LCD_TypeDef*)LCD_BASE)

#define LCD_USE8BIT_MODEL     0
#define USE_HORIZONTAL        0   ///< 是否横屏显示
#define LCD_LESS_PIXEL 		  240
#define LCD_MORE_PIXEL 		  320


//画笔颜色
#define WHITE       0xFFFF
#define BLACK      	0x0000	  
#define BLUE       	0x001F  
#define BRED        0XF81F
#define GRED 	    0XFFE0
#define GBLUE	    0X07FF
#define RED         0xF800
#define MAGENTA     0xF81F
#define GREEN       0x07E0
#define CYAN        0x7FFF
#define YELLOW      0xFFE0
#define BROWN 	    0XBC40 //棕色
#define BRRED 	    0XFC07 //棕红色
#define GRAY  	    0X8430 //灰色
	
void FSMC_Init(void);
void LCD_WR_REG(u16 cmd);
void LCD_WR_DATA(u16 data);
void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue);
u16  LCD_RD_DATA(void);
void LCD_ReadReg(u16 cmd, u8* Rval, int n);
void LCD_SetWindows(u16 startx, u16 starty, u16 endx, u16 endy);
void LCD_SetCursor(u16 Xpos, u16 Ypos);
void LCD_SetDirection(u8 direction);
void LCD_Clear(u16 Color);
void LCD_Init(void);
void LCD_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 color);
void Test(u16 StartX, u16 StartY, u16 EndX, u16 EndY, u16 color);
void Lcd_WriteData_16Bit(u16 Data);//写16位数据
void LCD_DrawPoint(u16 x, u16 y);

#endif
