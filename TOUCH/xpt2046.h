#ifndef __XPT2046_H
#define __XPT2046_H

#include "stm32f10x.h"
#include "sys.h"
#include "fsmcRam.h"
#include "display.h"
#include "at24cxx.h"
#include "stdlib.h"
#include "stdio.h"
#include "math.h"




#define  PASSWORD_LENGTH         6
#define  SAVE_PASSWORD_ADDR      0xF0
#define  PASSWORD_TERMINATOR     0x00  // 密码结束符
#define  PASSWORD_INITIALIZED    0xA0  // 密码结束符


// 消息类型定义
#define MSG_CLEAR_SCREEN   0
#define MSG_DRAW_TEXT      1
#define MSG_DRAW_RECT      2



#define TP_PRES_DOWN 0x80  //触屏被按下	  
#define TP_CATH_PRES 0x40  //有按键按下了

/**@struct 管理触摸屏系统参数结构体
 * @brief  none 
 * @details none 
 */
typedef struct 
{
    u8 (*init)(void); 	  ///< 初始化触摸屏控制器函数
    u8 (*scan)(u8);   	  ///< 扫描触摸屏函数
    void (*adjust)(void); ///< 触摸屏校准函数
	u16 x;
	u16 y;
    u16 x0;
	u16 y0;
    u8 sta;				  ///< 触摸屏触摸状态
	/* 触摸屏校准参数 */
	float xfac;
	float yfac;
	short xoff;
	short yoff;
	u8 touchtype;        ///< 触摸屏状态：1-横屏  0-竖屏
}_m_tp_dev;

extern _m_tp_dev tp_dev;


// 显示消息结构
typedef struct {
    uint8_t msg_type;//显示类型 0-清屏 1-显示英文字符串 2-显示中文字符串 3-显示矩形
	uint8_t size;
    uint8_t mode;
    char str[32];
    uint16_t sx;
    uint16_t sy;
	uint16_t ex;
    uint16_t ey;
	uint16_t color;
} Display_msg_t;


/* 这样得到的就是某一位输出/输入寄存器的地址，在后续代码中直接操作该地址，实现对某一单独I/O进行输入输出操作 */
#define  	T_CS		PFout(11) ///< PF11  CS
#define  	T_CLK		PBout(1)  ///< PB1   CLK 
#define  	T_DIN		PFin(8)   ///< PF8   DIN
#define  	T_DOUT		PFout(9)  ///< PF9   DOUT
#define  	T_PEN		PFin(10)  ///< PF10  PEN

#define READ_TIMES    5
#define LOST_VAL      1


void TP_Write_Byte(u8 data);
u16 TP_Read_AD(u8 cmd);///< 读取像素点AD值
u16 TP_Read_XOY(u8 xy);///< 根据命令读取x或y像素点AD值：多次读取滤波，消除误差
u8 TP_Read_XY(u16 *x, u16 *y);///< 读取x和y像素点AD值
u8 TP_Read_XY2(u16 *x,u16 *y);///< 连续两次读取x和y像素点AD值，误差不超过50
void TP_Save_Adjdata(void);///< 存储校准参数
u8 TP_Get_Adjdata(void);   ///< 获取校准参数
void TP_Adjust(void);
u8 TP_Scan(u8 tp);
u8 TP_Init(void);
void Display_ClearScreen(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey,uint16_t color);
void Display_DrawText(uint16_t sx, uint16_t sy, const char *str, uint8_t size,uint8_t mode);
void TP_key_staset(u16 x, u16 y, u8 keyx, u8 sta);
u8 TP_Get_keynum(u16 x, u16 y);
/* 密码相关函数 */
void password_manager_init(void);			   ///< 密码存储初始化
u8 verify_password(const char* input_password);///< 验证密码
u8 get_password(char* password);               ///< 获取密码
void TP_Save_Password(const char* password);   ///< 保存密码
u8 TP_Get_Password(char* password) ;


#endif
