#ifndef __DISPLAY_H
#define __DISPLAY_H

#include "stm32f10x.h"                  // Device header
#include "fsmcRam.h"
#include "string.h"

extern _lcd_dev lcddev;
extern u16 POINT_COLOR,BACK_COLOR; 
extern u8** kbd_tbl;

/* 字符显示函数 */
void LCD_ShowChar(u16 x,u16 y,u16 fc, u16 bc, u8 num, u8 size, u8 mode);///< 显示单个英文字符
void LCD_DrawFont16(u16 x,u16 y,u16 fc, u16 bc, u8 *s,u8 mode);///< 显示单个中文
void LCD_ShowString(u16 x, u16 y, u8 *str, u8 size, u8 mode);///< 显示英文字符串
void LCD_ShowStr_CH_EH(u16 x,u16 y,u16 fc, u16 bc, u8 *str, u8 size, u8 mode);///< 显示中英文字符串
void LCD_ShowStr_Mid(u16 x,u16 y,u16 fc, u16 bc, u8* str,u8 size,u16 width,u8 mode); 
/* 图形显示函数 */
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2);///< 绘制直线
void _draw_circle_8(int xc, int yc, int x, int y);
void LCD_circle(int xc, int yc,u16 c,int r, int fill);
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size);
/* 键盘显示 */
void Load_Keyboard(u16 x, u16 y, u8 **kbtbl);///< 加载键盘
#endif
