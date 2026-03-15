#include "xpt2046.h"
#include "FreeRTOS.h" 
#include "queue.h"


extern QueueHandle_t xDisplayQueue;

#include "task.h"
_m_tp_dev tp_dev =
{
	TP_Init,
	TP_Scan,
	TP_Adjust,
	0,
	0,
 	0,
	0,
	0,
	0,
	0,
	0,	  	 		
	0,
	0,
};

u8  CMD_RDX=0xD0;
u8  CMD_RDY=0x90;


/**
 * @brief 	向触摸屏发送一个字节数据
 * @param 	data:需要发送的数据
 * @return 	None
 * @details None
 * @see 	None
 */
//void TP_Write_Byte(u8 data) 
//{
//	u8 i;
//	T_CS=0;
//	T_CLK = 0;	
//	for(i = 0; i < 8; i++)
//	{
//		if(data & 0x80) T_DOUT = 1;///< DIN在DCLK前有效：数据高位先行
//		else T_DOUT = 0;
//		data <<= 1;
//		
//		delay_us(1);///< 对于XPT2046来说DIN在DCLK高电平保持至少200ns
//		T_CLK = 1;  ///< 拉高时钟线--上升沿：数据采样
//		delay_us(1);
//		T_CLK = 0;///< 拉低时钟线--下降沿：数据发送
//	}	
//}

void TP_Write_Byte(u8 data) 
{
	u8 i;
	T_CS=0;
	T_CLK = 0;	
	for(i = 0; i < 8; i++)
	{
		if(data & 0x80) T_DOUT = 1;///< DIN在DCLK前有效：数据高位先行
		else T_DOUT = 0;
		data <<= 1;
		
		delay_us(1);///< 对于XPT2046来说DIN在DCLK高电平保持至少200ns
		T_CLK = 1;  ///< 拉高时钟线--上升沿：数据采样
		delay_us(1);
		T_CLK = 0;///< 拉低时钟线--下降沿：数据发送
	}	
}



/**
 * @brief 	触摸屏读取AD转换值
 * @param 	cmd: 控制指令 读取x轴坐标：0xD0 读取y轴坐标：0x90
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u16 TP_Read_AD(u8 cmd) 
{
	u8 i;
	u16 Num=0;
	TP_Write_Byte(cmd);///< 发送控制指令
	
	T_CLK=1;///< 根据时序图，完整时序部分，可消除BUSY信号，也可产生一个下降沿，从机DOUT输出数据

	for(i=0;i<16;i++)
	{
		Num <<= 1;  ///< SPI通信接收数据从高位开始接收：因此接收后左移
		T_CLK=0;   
		delay_us(1);///< 在上升 沿采样数据
		T_CLK=1;
		if(T_DIN)Num++;///< 读取数据
	}
	Num >>= 4;  ///< 只有高12位有用
	T_CS = 1;	///< 拉高片选，释放设备
	return (Num);
}



/**
 * @brief 	多次读取数据滤波
 * @param 	
 * @return 	
 * @details 
 * @see 	
 */
u16 TP_Read_XOY(u8 xy) 
{
	u8 i, j;
	u16 buf[READ_TIMES];
	u16 sum=0;
	u16 temp;
	for(i=0;i<READ_TIMES;i++) buf[i] = TP_Read_AD(xy);
	/* 对多次读取的数据进行排序：采用冒泡排序 */
	for(i=0;i<READ_TIMES;i++)
	{
		for(j=i+1;j<READ_TIMES;j++)
		{
			if(buf[i]>buf[j])//升序排列
			{
				temp=buf[i];
				buf[i]=buf[j];
				buf[j]=temp;
			}
		}
	}
	sum=0;
	for(i=LOST_VAL;i<READ_TIMES-LOST_VAL;i++) sum+=buf[i];
	temp = sum/(READ_TIMES-2*LOST_VAL);
	return temp;
}


/**
 * @brief 	读取x和y坐标
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u8 TP_Read_XY(u16 *x, u16 *y) 
{
	u16 xtemp,ytemp;			 	 		  
	xtemp = TP_Read_XOY(CMD_RDX);
	ytemp = TP_Read_XOY(CMD_RDY);	  												   
	if(xtemp < 100 || ytemp < 100) return 0;//读数失败
	*x = xtemp;
	*y = ytemp;
	return 1;//读数成功
}

#define ERR_RANGE 50 //误差范围 

u8 TP_Read_XY2(u16 *x,u16 *y) 
{
	u16 x1,y1;
 	u16 x2,y2;
 	u8 flag;    
    flag=TP_Read_XY(&x1,&y1);   

    if(flag==0)return(0);
    flag=TP_Read_XY(&x2,&y2);	
    if(flag==0)return(0);   
    if(((x2<=x1&&x1<x2+ERR_RANGE)||(x1<=x2&&x2<x1+ERR_RANGE))//前后两次采样在+-50内
    &&((y2<=y1&&y1<y2+ERR_RANGE)||(y1<=y2&&y2<y1+ERR_RANGE)))
    {
        *x=(x1+x2)/2;
        *y=(y1+y2)/2;
        return 1;
    }else return 0;	  
} 


/**
 * @brief 	校准触摸屏
 * @param 	None
 * @return 	None
 * @details None
 * @see 	None
 */
void TP_Drow_Touch_Point(u16 x,u16 y,u16 color)
{
	POINT_COLOR = color;
	LCD_DrawLine(x-12,y,x+13,y);//横线
	LCD_DrawLine(x,y-12,x,y+13);//竖线
	LCD_DrawPoint(x+1,y+1);
	LCD_DrawPoint(x-1,y+1);
	LCD_DrawPoint(x+1,y-1);
	LCD_DrawPoint(x-1,y-1);
	LCD_circle(x,y,POINT_COLOR,6,0);//画中心圈
}

#define SAVE_ADDR_BASE  40
/**
 * @brief 	存储校准参数
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void TP_Save_Adjdata(void) 
{
	s32 temp;
	u8 temp1;
	temp = tp_dev.xfac*100000000;
	AT24CXX_WriteLenByte(SAVE_ADDR_BASE,temp,4);///< x校准因子
	
	temp = tp_dev.yfac*100000000;
	AT24CXX_WriteLenByte(SAVE_ADDR_BASE+4,temp,4);///< y校准因子

	AT24CXX_WriteLenByte(SAVE_ADDR_BASE+8,tp_dev.xoff,2);///< x偏移量
	AT24CXX_WriteLenByte(SAVE_ADDR_BASE+10,tp_dev.yoff,2);///< y偏移量
	AT24CXX_WriteOneByte(SAVE_ADDR_BASE+12,tp_dev.touchtype);///< 触摸屏类型
	temp1 = 0xA0;  
	AT24CXX_WriteOneByte(SAVE_ADDR_BASE+13,temp1);///< 标记校准过
}

/**
 * @brief 	获取校准参数
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u8 TP_Get_Adjdata(void) 
{
    //printf("获取校准参数\r\n");
	u8 temp;
	temp = AT24CXX_ReadOneByte(SAVE_ADDR_BASE+13);
	if(temp==0xA0)///< 标记校准过了，可以直接读取校准数据
	{
		s32 tempfac;//修改
		tempfac=AT24CXX_ReadLenByte(SAVE_ADDR_BASE,4);
		tp_dev.xfac=(float)tempfac/100000000;///< 注意这里需要添加float,遇到运算需要多考虑一下
		
		tempfac=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+4,4);
		tp_dev.yfac=(float)tempfac/100000000;
		
		tp_dev.xoff=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+8,2);
		tp_dev.yoff=AT24CXX_ReadLenByte(SAVE_ADDR_BASE+10,2);
		tp_dev.touchtype=AT24CXX_ReadOneByte(SAVE_ADDR_BASE+12);
		if(tp_dev.touchtype)///< 横屏
		{
			CMD_RDX=0x90;
			CMD_RDY=0xD0;
		}
		else///< 竖屏
		{
			CMD_RDX=0xD0;
			CMD_RDY=0x90;
		}
		return 1;///< 读取校准参数成功
	}
	return 0;///< 读取校准参数失败
}
/**
 * @brief 	简短描述函数的功能
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void TP_Adj_Info_Show(u16 x0,u16 y0,u16 x1,u16 y1,u16 x2,u16 y2,u16 x3,u16 y3,u16 fac)
{	  
	POINT_COLOR=RED;
	LCD_ShowString(40,140,"x1:",16,1);
 	LCD_ShowString(40+80,140,"y1:",16,1);
 	LCD_ShowString(40,160,"x2:",16,1);
 	LCD_ShowString(40+80,160, "y2:",16,1);
	LCD_ShowString(40,180, "x3:",16,1);
 	LCD_ShowString(40+80,180, "y3:",16,1);
	LCD_ShowString(40,200, "x4:",16,1);
 	LCD_ShowString(40+80,200, "y4:",16,1);  
 	LCD_ShowString(40,220, "fac is:",16,1);
	
	LCD_ShowNum(40+24,140,x0,4,16);		//显示数值
	LCD_ShowNum(40+24+80,140,y0,4,16);	//显示数值
	LCD_ShowNum(40+24,160,x1,4,16);		//显示数值
	LCD_ShowNum(40+24+80,160,y1,4,16);	//显示数值
	LCD_ShowNum(40+24,180,x2,4,16);		//显示数值
	LCD_ShowNum(40+24+80,180,y2,4,16);	//显示数值
	LCD_ShowNum(40+24,200,x3,4,16);		//显示数值
	LCD_ShowNum(40+24+80,200,y3,4,16);	//显示数值
 	LCD_ShowNum(40+56,220,fac,3,16); 	//显示数值,该数值必须在95~105范围之内.
}

/**
 * @brief 	扫描触摸屏函数
 * @param 	tp: 0-屏幕坐标  1-物理坐标
 * @return 	当前屏幕状态, 0-未被触摸  1-被触摸
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u8 TP_Scan(u8 tp) 
{
	if(T_PEN == 0)///< 有触摸
	{
		if(tp){
			TP_Read_XY2(&tp_dev.x, &tp_dev.y);	///< 读取物理坐标
		}
		else if(TP_Read_XY2(&tp_dev.x, &tp_dev.y))	///< 读取屏幕坐标
		{
			tp_dev.x = tp_dev.xfac * tp_dev.x + tp_dev.xoff;
			tp_dev.y = tp_dev.yfac * tp_dev.y + tp_dev.yoff;
		}
		if((tp_dev.sta & TP_PRES_DOWN) == 0)///< 更新触摸屏状态：如果长时间触摸，则保持初次触摸结果
		{
			tp_dev.sta = TP_PRES_DOWN | TP_CATH_PRES;
			tp_dev.x0  = tp_dev.x;
			tp_dev.y0  = tp_dev.y;
		}
	}
	else///< 无触摸
	{
		if(tp_dev.sta & TP_PRES_DOWN)///< 清除之前触摸状态
		{
			tp_dev.sta &= ~(1<<7);
		}
		else
		{
			tp_dev.x0  = 0;
			tp_dev.y0  = 0;
			tp_dev.x   = 0xffff;
			tp_dev.y   = 0xffff;
		}
	}
	return tp_dev.sta & TP_PRES_DOWN;///< 返回当前的触屏状态
}

/**
 * @brief 	校准触摸屏
 * @param 	None
 * @return 	None
 * @details None
 * @see 	None
 */
void TP_Adjust(void) 
{
	u8 cnt = 0;///< 记录当前处理的是第几个点
	u16 pos_temp[4][2];///< 储存四个坐标的AD值
	
	u16 outtime = 0;
	u32 tem1,tem2;
	u16 d1,d2;
	float fac; 	
	/* 显示提示校准信息 */
	POINT_COLOR = BLUE;
	BACK_COLOR  = WHITE;
	LCD_ShowString(10,40,"Please use the stylus click",16,1);
	LCD_ShowString(10,56,"the cross on the screen.",16,1);
	LCD_ShowString(10,72,"The cross will always move",16,1);
	LCD_ShowString(10,88,"until the screen adjustment",16,1);
	LCD_ShowString(10,104,"is completed.",16,1);
	
	TP_Drow_Touch_Point(20,20,RED);//画点1 
	/* 保证初始状态 */
	tp_dev.sta = 0;
	tp_dev.xfac = 0;
	
	while(1)///< 建立超时机制：超过10秒未校准，退出校准，直接获取内存中的校准参数
	{
		tp_dev.scan(1);///< 检测触摸屏状态
		
		if((tp_dev.sta & 0xc0) == TP_CATH_PRES) ///< 按键按下后还未被处理
		{
			outtime = 0;///< 清除超时计数
			tp_dev.sta &= ~(1<<6);///< 标记按键已被处理
			/* 记录当前点的AD值/物理坐标 */
			pos_temp[cnt][0] = tp_dev.x;
			pos_temp[cnt][1] = tp_dev.y;
			
			cnt++;///< 画下一个点
			
			switch(cnt)
			{
				case 1:
					TP_Drow_Touch_Point(20,20,WHITE);///< 清除点1
					TP_Drow_Touch_Point(lcddev.width-20,20,RED);///< 画点2
					break;
				case 2:
					TP_Drow_Touch_Point(lcddev.width-20,20,WHITE);///< 清除点2
					TP_Drow_Touch_Point(20,lcddev.height-20,RED);///< 画点3
				    break;
				case 3:
					TP_Drow_Touch_Point(20,lcddev.height-20,WHITE);///< 清除点3
					TP_Drow_Touch_Point(lcddev.width-20,lcddev.height-20,RED);///< 画点4
					break;
				case 4:///< 处理四个点
					/* 1、先判断四个点对边及对角线是否相等，保证物理坐标没问题 */
					tem1 = abs(pos_temp[0][0] - pos_temp[1][0]);///< x1 - x2
				    tem2 = abs(pos_temp[0][1] - pos_temp[1][1]);///< y1 - y2
					tem1 *= tem1;
				    tem2 *= tem2;
				    d1 = sqrt(tem1+tem2);///< 得到1,2点之间的距离
				  
				    tem1 = abs(pos_temp[2][0] - pos_temp[3][0]);///< x3 - x4
				    tem2 = abs(pos_temp[2][1] - pos_temp[3][1]);///< y3 - y4
					tem1 *= tem1;
				    tem2 *= tem2;
				    d2 = sqrt(tem1+tem2);///< 得到3,4点之间的距离
				   
					fac = (float)d1/d2;
					if(fac<0.95||fac>1.05||d1==0||d2==0)//不合格：重新画点   误差超过5%不合格
					{
						LCD_ShowString(10,250,"The first is not qualified",16,0);
						cnt=0;
 				    	TP_Drow_Touch_Point(lcddev.width-20,lcddev.height-20,WHITE);	//清除点4
   	 					TP_Drow_Touch_Point(20,20,RED);//画点1		

						TP_Adj_Info_Show(pos_temp[0][0],pos_temp[0][1],pos_temp[1][0],pos_temp[1][1],pos_temp[2][0],pos_temp[2][1],pos_temp[3][0],pos_temp[3][1],fac*100);//显示数据   
 						continue;///< 结束本次循环，开启下一循环
					}
					tem1=abs(pos_temp[0][0]-pos_temp[2][0]);//x1-x3
					tem2=abs(pos_temp[0][1]-pos_temp[2][1]);//y1-y3
					tem1*=tem1;
					tem2*=tem2;
					d1=sqrt(tem1+tem2);//得到1,3的距离
					
					tem1=abs(pos_temp[1][0]-pos_temp[3][0]);//x2-x4
					tem2=abs(pos_temp[1][1]-pos_temp[3][1]);//y2-y4
					tem1*=tem1;
					tem2*=tem2;
					d2=sqrt(tem1+tem2);//得到2,4的距离
					
					fac=(float)d1/d2;
					if(fac<0.95||fac>1.05)//不合格：重新画点
					{
						LCD_ShowString(10,250,"The second is not qualified",16,0);
						cnt=0;
 				    	TP_Drow_Touch_Point(lcddev.width-20,lcddev.height-20,WHITE);	//清除点4
   	 					TP_Drow_Touch_Point(20,20,RED);						     		//画点1
 						TP_Adj_Info_Show(pos_temp[0][0],pos_temp[0][1],pos_temp[1][0],pos_temp[1][1],pos_temp[2][0],pos_temp[2][1],pos_temp[3][0],pos_temp[3][1],fac*100);//显示数据   
						continue;
					}
					//对角线相等
					tem1=abs(pos_temp[1][0]-pos_temp[2][0]);//x1-x3
					tem2=abs(pos_temp[1][1]-pos_temp[2][1]);//y1-y3
					tem1*=tem1;
					tem2*=tem2;
					d1=sqrt(tem1+tem2);//得到1,4的距离
	
					tem1=abs(pos_temp[0][0]-pos_temp[3][0]);//x2-x4
					tem2=abs(pos_temp[0][1]-pos_temp[3][1]);//y2-y4
					tem1*=tem1;
					tem2*=tem2;
					d2=sqrt(tem1+tem2);//得到2,3的距离
					fac=(float)d1/d2;
					if(fac<0.95||fac>1.05)//不合格：重新画点
					{
						LCD_ShowString(10,250,"The third is not qualified",16,0);
						cnt=0;
 				    	TP_Drow_Touch_Point(lcddev.width-20,lcddev.height-20,WHITE);	//清除点4
   	 					TP_Drow_Touch_Point(20,20,RED);								//画点1
 						TP_Adj_Info_Show(pos_temp[0][0],pos_temp[0][1],pos_temp[1][0],pos_temp[1][1],pos_temp[2][0],pos_temp[2][1],pos_temp[3][0],pos_temp[3][1],fac*100);//显示数据   
						continue;
					}
					
					//计算结果
					tp_dev.xfac=(float)(lcddev.width-40)/(pos_temp[1][0]-pos_temp[0][0]);//得到xfac		 
					tp_dev.xoff=(lcddev.width-tp_dev.xfac*(pos_temp[1][0]+pos_temp[0][0]))/2;//得到xoff
						  
					tp_dev.yfac=(float)(lcddev.height-40)/(pos_temp[2][1]-pos_temp[0][1]);//得到yfac
					tp_dev.yoff=(lcddev.height-tp_dev.yfac*(pos_temp[2][1]+pos_temp[0][1]))/2;//得到yoff
					
					
					if(abs(tp_dev.xfac)>2 || abs(tp_dev.yfac)>2)//触屏和预设的相反了.
					{
						LCD_ShowString(10,250,"The four is not qualified",16,0);
						cnt=0;
 				    	TP_Drow_Touch_Point(lcddev.width-20,lcddev.height-20,WHITE);	//清除点4
   	 					TP_Drow_Touch_Point(20,20,RED);								//画点1
						LCD_ShowString(40,26, "TP Need readjust!",16,1);
						tp_dev.touchtype = !tp_dev.touchtype;//修改触屏类型.
						if(tp_dev.touchtype)//X,Y方向与屏幕相反
						{
							CMD_RDX=0X90;
							CMD_RDY=0XD0;	 
						}else				   //X,Y方向与屏幕相同
						{
							CMD_RDX=0XD0;
							CMD_RDY=0X90;	 
						}			    
						continue;
					}		
					POINT_COLOR = BLUE;
					LCD_Clear(WHITE);//清屏
					LCD_ShowString(35,110, "Touch Screen Adjust OK !",16,1);//校正完成
					delay_ms(1000);
					TP_Save_Adjdata(); 
 					LCD_Clear(WHITE);//清屏   
					return;//校正完成
			}
		}
		delay_ms(10);
		outtime++;
		if(outtime>1000)
		{
			LCD_Clear(WHITE);//清屏
			TP_Get_Adjdata();///< 获取校准参数
			break;
		}
	}
	
}

/**
 * @brief 	初始化触摸屏引脚
 * @param 	None
 * @return 	None
 * @details None
 * @see 	None
 */
u8 TP_Init(void) 
{
    /* 只有时钟开启了后续的操作才有效 */
	GPIO_InitTypeDef GPIO_InitStructure;
	/* 开启GPIO时钟：GPIO时钟挂载在APB2总线上 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB|RCC_APB2Periph_GPIOF, ENABLE);
	/* SPI时钟信号CLK--推挽输出 */
	GPIO_InitStructure.GPIO_Mode   = GPIO_Mode_Out_PP;///< 推挽输出
	GPIO_InitStructure.GPIO_Pin    = GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Speed  = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_SetBits(GPIOB, GPIO_Pin_1);///< 初始状态--上拉
	/* SPI数据输入信号线--PF8     笔触中断信号线--PF10*/
	GPIO_InitStructure.GPIO_Mode   = GPIO_Mode_IPU;///< 浮空/上拉输入
	GPIO_InitStructure.GPIO_Pin    = GPIO_Pin_8 | GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed  = GPIO_Speed_50MHz;
	GPIO_Init(GPIOF, &GPIO_InitStructure);
	GPIO_SetBits(GPIOF, GPIO_Pin_8 | GPIO_Pin_10);///< 初始状态--上拉
	/* SPI数据输出信号线--PF9     SPI片选信号线--PF11*/
	GPIO_InitStructure.GPIO_Mode   = GPIO_Mode_Out_PP;///< 推挽输出
	GPIO_InitStructure.GPIO_Pin    = GPIO_Pin_9 | GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed  = GPIO_Speed_50MHz;
	GPIO_Init(GPIOF, &GPIO_InitStructure);
	
	GPIO_SetBits(GPIOF, GPIO_Pin_9 | GPIO_Pin_11);///<初始状态--上拉
	GPIO_ResetBits(GPIOB, GPIO_Pin_1);///<时钟线初始状态--为低电平
	
	TP_Read_XY2(&tp_dev.x, &tp_dev.y);
 	AT24CXX_Init();///< 初始化24CXX
	if(TP_Get_Adjdata()) ///< 获取校准参数
	{
		return 0;
	}
	else
	{ 				
	    LCD_Clear(WHITE);///< 清屏
	    TP_Adjust();  ///< 屏幕校准 
	 }			
	 return 1; 		
}


/**
 * @brief 	简短描述函数的功能
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void TP_key_staset(u16 x, u16 y, u8 keyx, u8 sta) 
{
	u16 i = keyx / 3, j = keyx % 3;///< 确定行列
	if(keyx>16) return;			   ///< 限制输入范围
	
	if(sta)
		LCD_Fill(x+j*80+1,y+i*30+1,x+j*80+78,y+i*30+28,GREEN);///< 1、sta-1 按下：显示绿色  按键表第2个‘  ’不需要改变  !=的优先级大于&&
	else   
		LCD_Fill(x+j*80+1,y+i*30+1,x+j*80+78,y+i*30+28,WHITE);///< 2、按键松开显示白色 
	
	LCD_ShowStr_Mid(x+j*80,y+7+30*i,BLUE,WHITE,(u8*)kbd_tbl[keyx],16,80,0);///< 3、恢复显示数字
}


/**
 * @brief 	获取屏幕坐标对应的键盘坐标
 * @param 	x: 键盘横坐标的范围
 * @param 	y: 键盘纵坐标的范围
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u8 TP_Get_keynum(u16 x, u16 y) 
 {
	u8 i,j;
	u8 key = 0;
	static u8 key_x = 0;
	
	tp_dev.scan(0);
	if(tp_dev.sta & TP_PRES_DOWN)
	{
		for(i=0;i<4;i++)
		{
			for(j=0;j<3;j++)
			{
			/* 1、根据屏幕坐标在键盘坐标的范围，确定键盘值：值为1-12 */
				if(((tp_dev.x0 > (x+80*j))&&(tp_dev.x0<(x+80*j+80)))&&((tp_dev.y0>(y+30*i))&&(tp_dev.y0<(y+30*i+30))))
				{
					key = i*3 + j + 1;
					break;///< 完全终止当前循环：只跳出它所在的那一层循环
				}
			}
			/* 2、更新按键按下的状态 */
			if(key)
			{
				if(key_x == key) key = 0;///< 多次按下同一个键只改变一次状态，长按也是
				else///< 实现按键切换时颜色的变化；之前按下的按键恢复白色，现在按下的按键变为绿色
				{
					TP_key_staset(x,y,key_x-1,0);///< 清除旧状态----清除上一次按键的状态
					key_x = key;///< 更新记录--改变当前按键的颜色
					TP_key_staset(x,y,key_x-1,1);//设置新状态--按键按下，变为绿色	
				}
				break;
			}
		}
	}
	else if(key_x)/* 没有检测到按键按下 */
	{
		TP_key_staset(x,y,key_x-1,0);//恢复最后一个按键初始状态
		key_x = 0;//恢复初始值
	}
	return key;
}

/**
 * @brief 	获取密码
 * @param 	第一个输入参数
 * @return 	返回值
 * @details  
 * @see 	 
 */
u8 get_password(char* password) 
{
	u8 key_num;
	u8 n = 0;
	u32 last_key_time = xTaskGetTickCount(); // 记录上一次按键时间
	Display_msg_t display_msg;
	
	while(1)
	{
		key_num = TP_Get_keynum(0, 200);///< 返回的是1-12的键盘值
		if(key_num)
		{
			last_key_time = xTaskGetTickCount();//更新上次按键时间
			
			/* 1、输入的是数字:限制输入密码的位数 */ 
			if(key_num <10 && n < PASSWORD_LENGTH)///< 限制输入6位密码：密码范围是'0','1','2','3'...'9' 
			{
				password[n++]=key_num + '0';///<将其转化为字符
			}
			/* 2、输入的是*---Del键 */
			else if(key_num == 10)
			{
				if(n > 0) password[--n] = ' ';
			}
			/* 3、输入的是 0 */
			else if(key_num == 11 && n < PASSWORD_LENGTH)
			{
				password[n++] = '0';
			}
			/* 4、输入的是#---Enter键 */
			if(key_num == 12)
			{
				if(n<6)return 0;
				Display_ClearScreen(80+1,170+1,240-1,200-1,WHITE);
				return 1;
			}
			Display_ClearScreen(80+1,170+1,240-1,200-1,WHITE);
			if(n == 0) Display_DrawText(80+17, 170+7," ",16,1);
			if(n == 1) Display_DrawText(80+17, 170+7,"*",16,1);
			if(n == 2) Display_DrawText(80+17, 170+7,"**",16,1);	
			if(n == 3) Display_DrawText(80+17, 170+7,"***",16,1);			
			if(n == 4) Display_DrawText(80+17, 170+7,"****",16,1);			
			if(n == 5) Display_DrawText(80+17, 170+7,"*****",16,1);	
			if(n == 6) Display_DrawText(80+17, 170+7,"******",16,1);
		}
		if((xTaskGetTickCount() - last_key_time) > 10000)//超过10s未输入，则不再等待输入，归0
		{
			for(int i = 0; i < PASSWORD_LENGTH; i++)
			{
				password[i] = ' ';
			}
			Display_ClearScreen(80+1,170+1,240-1,200-1,WHITE);	
			return 0;
		}
	}
}

/**
 * @brief 	存储密码
 * @param 	密码字符串
 * @return 	none
 * @details 
 * @see 	
 */
void TP_Save_Password(const char* password) 
{
	///< 1、存储密码长度
	AT24CXX_WriteOneByte(SAVE_PASSWORD_ADDR, PASSWORD_LENGTH);
	///< 2、存储密码内容
	for(int i = 0; i < PASSWORD_LENGTH; i++)
	{
		AT24CXX_WriteOneByte(SAVE_PASSWORD_ADDR+1+i,password[i]);
		//printf("password[%d] = %c\r\n", i, password[i]);
	}
	///< 3、存储结束符
	AT24CXX_WriteOneByte(SAVE_PASSWORD_ADDR+1+PASSWORD_LENGTH, PASSWORD_TERMINATOR);
	///< 4、存储标志位
	AT24CXX_WriteOneByte(SAVE_PASSWORD_ADDR+1+PASSWORD_LENGTH, PASSWORD_INITIALIZED);
}

/**
 * @brief 	读取存储密码
 * @param 	密码字符串
 * @return 	none
 * @details 
 * @see 	
 */
u8 TP_Get_Password(char* password) 
{
	///< 1、获取存储标志位
	u8 flag = AT24CXX_ReadOneByte(SAVE_PASSWORD_ADDR+1+PASSWORD_LENGTH);
	///< 2、获取存储密码内容
	if(flag == PASSWORD_INITIALIZED)
	{
		for(int i = 0; i < PASSWORD_LENGTH; i++)
		{
			password[i] = AT24CXX_ReadOneByte(SAVE_PASSWORD_ADDR+1+i);
		}
		return 1;
	}
	return 0;
}

/**
 * @brief 	密码初始化管理
 * @param 	
 * @return 	
 * @details 
 * @see 	
 */
void password_manager_init(void) 
{
	u8 init_flag;
	init_flag = AT24CXX_ReadOneByte(SAVE_PASSWORD_ADDR+PASSWORD_LENGTH+1);
	if(init_flag != PASSWORD_INITIALIZED){
		///< 未初始化，写入默认密码"123456"
		//printf("密码初始化存储\r\n");
        const char default_password[] = "123456";
		TP_Save_Password(default_password);
	}
}

/**
 * @brief 	验证密码
 * @param 	
 * @return 	
 * @details 
 * @see 	
 */
u8 verify_password(const char* input_password) 
{
	char stored_password[PASSWORD_LENGTH];
	///< 1、读取存储的密码
	u8 flag = TP_Get_Password(stored_password);
	///< 2、比较输入密码和存储密码的是否相等
	if(flag) return((strncmp(input_password, (char*)stored_password,PASSWORD_LENGTH)==0));
	else 
		return 0;
}


// 发送清屏命令
void Display_ClearScreen(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey,uint16_t color)
{
    Display_msg_t msg = {
        .msg_type = MSG_CLEAR_SCREEN,
		.sx=sx,
		.sy=sy,
		.ex=ex,
		.ey=ey,
        .color = color
    };
    xQueueSend(xDisplayQueue, &msg, portMAX_DELAY);
}

// 发送文本显示命令
void Display_DrawText(uint16_t sx, uint16_t sy,const char *str, uint8_t size,uint8_t mode)
{
    Display_msg_t msg = {
        .msg_type = MSG_DRAW_TEXT,
        .sx = sx,
        .sy = sy,
		//.str = str,str是一个常量，不能对其进行赋值
		.size = size,
		.mode = mode
    };
	
    strncpy(msg.str, str, sizeof(msg.str)-1);
    msg.str[sizeof(msg.str)-1] = '\0';

    xQueueSend(xDisplayQueue, &msg, portMAX_DELAY);
}

//// 直接绘制函数（带互斥保护）
//void Display_DrawTextDirect(const char *text, uint16_t x, uint16_t y, 
//                           uint16_t color, uint16_t bg_color)
//{
//    if(xSemaphoreTake(xDisplayMutex, 100 / portTICK_PERIOD_MS) == pdTRUE)
//    {
//        LCD_SetTextColor(color, bg_color);
//        LCD_DisplayString(x, y, text);
//        xSemaphoreGive(xDisplayMutex);
//    }
//}