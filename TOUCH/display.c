#include "display.h"
#include "font.h"

u8** kbd_tbl;

/**
 * @brief 	LCD显示单个字符
 * @param 	x:字符显示起始位置横坐标
			y:字符显示起始位置纵坐标
			fc:字符显示颜色
			bc:字符显示背景色
			num:显示字符的ASCLL码
			size:显示字符的字模大小
			mode:1-叠加显示 0-非叠加显示
 * @return 	None
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_ShowChar(u16 x,u16 y,u16 fc, u16 bc, u8 num, u8 size, u8 mode) 
{
	u8 temp;
	u8 pos, t;
	u16 colortemp = POINT_COLOR;
	/* 1、设置字符的显示窗口 */
	num = num - ' ';///< 获取该字符在字模数组中的序号：确定行
	LCD_SetWindows(x, y, x+size/2-1, y+size-1);///< 注意这里-1
	/* 2、注意是叠加显示还是非叠加显示 */
	if(!mode)///< 非叠加显示：背景色改掉
    {
		for(pos = 0; pos < size; pos++)
		{
			if(size == 12) temp = asc2_1206[num][pos];///< 确定列
			else temp = asc2_1608[num][pos];
			for(t = 0; t < size / 2; t++)//挨着画点
			{
				if(temp&0x01)LCD_WR_DATA(fc);///< 低位先行：逆向取模
				else LCD_WR_DATA(bc);
				temp >>= 1;
			}
		}
    }
	else
	{ 
		for(pos = 0; pos < size; pos++)
		{
			if(size == 12) temp = asc2_1206[num][pos];
			else temp = asc2_1608[num][pos];
			for(t = 0; t < size / 2; t++)
			{
				POINT_COLOR = fc; 
				/* 这里需要确定画点的位置，因为不是挨着画点 */
				if(temp&0x01)LCD_DrawPoint(x+t, y+pos);///< 低位先行：逆向取模
				temp >>= 1;
			}
		}
	}
	POINT_COLOR = colortemp;	
	LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);//恢复窗口为全屏   
}

/**
 * @brief 	LCD显示单个汉字
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_DrawFont16(u16 x,u16 y,u16 fc, u16 bc, u8 *s,u8 mode) 
{
	u16 i, j, t;
	u16 HZnum;
	u8 temp;
	u16 x0 = x;
	/* 1、确定当前字体数组的大小 */
	HZnum = sizeof(tfont16) / sizeof(typFNT_GB16);
	/* 2、查找需要显示中文字符的位置 */
	for(i = 0; i < HZnum; i++)
	{
		/* 3、判断当前字符是否为需要显示的汉字 */
		if(tfont16[i].Index[0] == *(s) && tfont16[i].Index[1] == *(s + 1))
		{
			/* 设置显示窗口 */
			LCD_SetWindows(x, y, x + 16 - 1, y + 16 -1);
			/* 1行两个字节 总共16行*/
			for(j = 0; j < 16 * 2; j++)
			{
				temp = tfont16[i].Msk[j];
				for(t = 0; t < 8; t++)
				{
					if(!mode)
					{
						if(temp & 0x80) LCD_WR_DATA(fc);///< 高位先行：取模方式是顺向的
						else LCD_WR_DATA(bc);
					}
					else
					{
						POINT_COLOR = fc; 
						/* 这里需要确定画点的位置，因为不是挨着画点 */
						if(temp&0x80)LCD_DrawPoint(x, y);///< 高位先行
						x++;
						if((x-x0)==24)///< 更新一行
						{
							x = x0;
							y++;
							break;
						}
					}
					temp <<= 1;
				}
				
			}
		}
		continue;
	}
	LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);//恢复窗口为全屏  
}

/**
 * @brief 	LCD显示字符串
 * @param 	x:
 * @param 	y:
 * @param 	fc:
 * @param 	bc:
 * @param 	str:
 * @param 	size:
 * @param 	mode:

 * @return 	None
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_ShowStr_CH_EH(u16 x,u16 y,u16 fc, u16 bc, u8 *str, u8 size, u8 mode) 
{
	u16 x0 = x;
	u8 bHz = 0;///< 标记当前字符按照为ASCLL码处理还是中文字符处理
	while(*str != 0)
	{
		if(!bHz)
		{
			if((x > lcddev.width - size/2) || (y > lcddev.height - size)) return;
			if(*str > 0x80) bHz = 1;
			else
			{
				if(*str == 0x0D)///< 换行
				{
					y += size;
					x = x0;
					str++;
				}
				else
				{
					if(size > 16)
					{
						LCD_ShowChar(x,y,fc,bc,*str, 16, mode);
						x+=8; //字符,为全字的一半
					}
					else 
					{
						LCD_ShowChar(x,y,fc,bc,*str,size,mode);
						x+=size/2; //字符,为全字的一半
					}
				}
				str++;
			}
		}
		else
		{
			if(x>(lcddev.width-size)||y>(lcddev.height-size)) return;  
            bHz=0;//有汉字库    
			
/*			if(size==32)
			GUI_DrawFont32(x,y,fc,bc,str,mode);	 	
			else if(size==24)
			GUI_DrawFont24(x,y,fc,bc,str,mode);	
			else*/
			LCD_DrawFont16(x,y,fc,bc,str,mode);
				
	        str += 2; 
	        x += size;//下一个汉字位置偏移	 
		}
	}
}

/**
 * @brief 	在某一行显示英文字符串
 * @param 	
 * @return 	None
 * @details None
 * @see 	None
 */
void LCD_ShowString(u16 x, u16 y, u8 *str, u8 size, u8 mode) 
{
	while((*str <= '~') && (*str >= ' '))///< 字符有效
	{
		if(x > (lcddev.width - 1) || y > (lcddev.height - 1)) return;///< 超过显示范围，无效
		LCD_ShowChar(x,y,POINT_COLOR,BACK_COLOR,*str,size,mode);
		x += size/2;
		str++;
	}
}



/**
 * @brief 	字符显示在矩形正中间
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */

void LCD_ShowStr_Mid(u16 x, u16 y, u16 fc, u16 bc, u8* str,u8 size,u16 width,u8 mode) 
{
	u16 x1=0;
	u16 len=strlen((const char *)str);//字符串字节数
	len *= size/2;//首先计算触字符串总的宽度  
	
	if(len > width) LCD_ShowStr_CH_EH(x,y,fc,bc,str,size,mode);//如果字符串的长度超过了设定区间的大小，就不居中显示 ，直接显示
	else
	{ 
		x1 = (width - len) / 2;//计算字符串的起始坐标偏移值
	    LCD_ShowStr_CH_EH(x + x1,y,fc,bc,str,size,mode);
	}
}

/**
 * @brief 	画直线
 * @param 	x1:
 * @param 	y1:
 * @param 	x2:
 * @param 	y2:
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2) 
{
	u16 t; 
	int xerr=0, yerr=0, delta_x, delta_y, distance; 
	int incx, incy, uRow, uCol; 

	delta_x = x2-x1; ///< 计算坐标增量 
	delta_y = y2-y1; 
	
	uRow = x1; 
	uCol = y1; ///< 初始坐标
	/* 设置x单步方向 */
	if(delta_x > 0) incx=1; 			     
	else if(delta_x == 0) incx=0;		 ///< 垂直线 
	else {incx = -1; delta_x = -delta_x;}///< 斜率为负的情况
	/* 设置y单步方向 */
	if(delta_y>0) incy=1;                
	else if(delta_y==0)incy=0;          ///< 水平线 
	else{incy = -1;delta_y = -delta_y;} ///< 斜率为负的情况
	/* 选取基本增量坐标轴 */
	if( delta_x > delta_y) distance = delta_x;
	else distance = delta_y; 
	
	for(t = 0;t <= distance + 1; t++ )///< 画线输出 
	{  
		/* 画当前这个点 */
		LCD_DrawPoint(uRow,uCol);
		
		/* 确定下一个点的位置 */
		xerr += delta_x; 
		yerr += delta_y; 
		if(xerr > distance) 
		{ 
			xerr -= distance; 
			uRow += incx; ///< 更新
		} 
		if(yerr > distance) 
		{ 
			yerr -= distance; 
			uCol += incy; ///< 更新
		} 
	}  
}

/**
 * @brief 	画矩形
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_DrawRectangle(u16 x1, u16 y1, u16 x2, u16 y2)
{
	LCD_DrawLine(x1,y1,x2,y1);
	LCD_DrawLine(x1,y1,x1,y2);
	LCD_DrawLine(x1,y2,x2,y2);
	LCD_DrawLine(x2,y1,x2,y2);
} 

/**
 * @brief 	画圆
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void _draw_circle_8(int xc, int yc, int x, int y)
{
	LCD_DrawPoint(xc + x, yc + y);
	LCD_DrawPoint(xc - x, yc + y);
	LCD_DrawPoint(xc + x, yc - y);
	LCD_DrawPoint(xc - x, yc - y);
	LCD_DrawPoint(xc + y, yc + x);
	LCD_DrawPoint(xc - y, yc + x);
	LCD_DrawPoint(xc + y, yc - x);
	LCD_DrawPoint(xc - y, yc - x);
}

/**
 * @brief 	画圆
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_circle(int xc, int yc,u16 c,int r, int fill)
{
	int x = 0, y = r, yi, d;

	d = 3 - 2 * r;


	if (fill) 
	{
		// 如果填充（画实心圆）
		while (x <= y) {
			for (yi = x; yi <= y; yi++)
				_draw_circle_8(xc, yc, x, yi);

			if (d < 0) {
				d = d + 4 * x + 6;
			} else {
				d = d + 4 * (x - y) + 10;
				y--;
			}
			x++;
		}
	} else 
	{
		// 如果不填充（画空心圆）
		while (x <= y) {
			_draw_circle_8(xc, yc, x, y);
			if (d < 0) {
				d = d + 4 * x + 6;
			} else {
				d = d + 4 * (x - y) + 10;
				y--;
			}
			x++;
		}
	}
}

/**
 * @brief 	简短描述函数的功能
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u32 mypow(u8 m,u8 n)
{
	u32 result=1;	 
	while(n--)result*=m;    
	return result;
}


/**
 * @brief 	LCD_ShowNum
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size)
{         	
	u8 t,temp;
	u8 enshow=0;						   
	for(t=0;t<len;t++)
	{
		temp=(num/mypow(10,len-t-1))%10;
		if(enshow==0&&t<(len-1))
		{
			if(temp==0)
			{
				LCD_ShowChar(x+(size/2)*t,y,POINT_COLOR,BACK_COLOR,' ',size,0);
				continue;
			}else enshow=1; 
		 	 
		}
	 	LCD_ShowChar(x+(size/2)*t,y,POINT_COLOR,BACK_COLOR,temp+'0',size,0); 
	}
} 

/**
 * @brief 	加载键盘
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void Load_Keyboard(u16 x, u16 y, u8 **kbtbl) 
{
	u8 i;
	kbd_tbl=kbtbl;
	POINT_COLOR = RED;//全局变量 画键盘方框用红色线
	LCD_Fill(x,y,x+240,y+150,WHITE);
	
	LCD_ShowStr_CH_EH(70,40,BLUE, WHITE, "智能门禁系统", 16, 0);
	
	//LCD_DrawRectangle(x,y-30,x+240,y+120);
	LCD_DrawRectangle(x+80,y,x+160,y+120);
	LCD_DrawRectangle(x,y,x+240,y+30);
	LCD_DrawRectangle(x,y+60,x+240,y+90);
	POINT_COLOR = BLUE;
	//加载键盘数字
	for(i=0;i<15;i++)//数字显示在正中间 ，code不用显示在中间
	{
//		if(i==1)//code:不用显示在正中间
//			LCD_ShowStr_CH_EH(x+(i%3)*80+2,y+7+(i/3)*30,BLUE,WHITE,(u8*)kbtbl[i],16,0);
//		else
			LCD_ShowStr_Mid(x+(i%3)*80+2,y+7+(i/3)*30,BLUE,WHITE,(u8*)kbtbl[i],16,80,0);
	}
}







