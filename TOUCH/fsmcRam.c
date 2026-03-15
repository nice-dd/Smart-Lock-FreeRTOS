#include "fsmcRam.h"

_lcd_dev lcddev;
//画笔颜色,背景颜色
u16 POINT_COLOR = 0x0000,BACK_COLOR = 0xFFFF;  

void FSMC_Init(void){
	
	GPIO_InitTypeDef GPIO_InitStructure;
	//FSMC控制寄存器结构体
	FSMC_NORSRAMInitTypeDef  FSMC_NORSRAMInitStructure;
	//FSMC时序寄存器结构体
	FSMC_NORSRAMTimingInitTypeDef FSMC_ReadWriteTimingStructure; 
	//FSMC写时序寄存器结构体
    FSMC_NORSRAMTimingInitTypeDef FSMC_WriteTimingStructure;
	
	//FSMC AHB总线时钟开启
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB|RCC_APB2Periph_GPIOD|RCC_APB2Periph_GPIOE|RCC_APB2Periph_GPIOG,ENABLE);
	
	//PB0 推挽输出 背光控制
 	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;				 
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 		 //推挽输出
 	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
 	//PORTD复用推挽输出  
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_14|GPIO_Pin_15;				 //	//PORTD复用推挽输出  
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; 		 //复用推挽输出   
 	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOD, &GPIO_InitStructure); 
  	 
	//PORTE复用推挽输出  
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;				 //	//PORTD复用推挽输出  
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; 		 //复用推挽输出   
 	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOE, &GPIO_InitStructure);    	    	 											 

   	//PORTG复用推挽输出 A10
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_12;	 //PORTG复用推挽输出  PG12--片选
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; 		 //复用推挽输出   
 	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOG, &GPIO_InitStructure);
	
	/* 读时序--读数据过程中：数据线由外设驱动，着重读信号的时序设置 */
	FSMC_ReadWriteTimingStructure.FSMC_AccessMode       	 = FSMC_AccessMode_A;
	//地址保持时间
	FSMC_ReadWriteTimingStructure.FSMC_AddressHoldTime       = 0x00;
	//地址建立时间：在8080时序中是RS信号建立时间/RD信号高电平时间:数据从不稳定到稳定的时间
	FSMC_ReadWriteTimingStructure.FSMC_AddressSetupTime      = 0x06;
	//总线周转时间，在读写操作之间，总线从一个方向切换到另一个方向所需要的时间
	FSMC_ReadWriteTimingStructure.FSMC_BusTurnAroundDuration = 0x00;  
	//FSMC_ReadWriteTimingStructure.FSMC_CLKDivision 			 =
	/*在异步访问NOR FLASH、SRAM、或ROM时，数据线的时序配置不重要，可以忽略
	对于同步模式下的NOR FLASH有用，定义了在读取第一个数据之前需要等待的存储期时钟周期数，
	这有助于确保数据在读取时能够正确同步，对于异步存储器通常设置为0*/
	//FSMC_DataLatency 本成员设置数据保持时间，它表示在读取第一个数据之前要等待的周期数，该周期指同步时钟的周期，
	//本参数仅用于同步 NOR FLASH类型的存储器，控制其它类型的存储器时这个参数无效， 我们的SRAM属于异步通讯的存储器，用不到这个参数，所以配置为0即可。
	FSMC_ReadWriteTimingStructure.FSMC_DataLatency  		 = 0x00;
	/*数据建立时间--针对于外设表示RD信号低电平时间:stm32在RD信号上升沿读取总线上的数据，因此RD低电平时间必须满足外设的最低要求，至少等待355ns*/
	FSMC_ReadWriteTimingStructure.FSMC_DataSetupTime  		 = 0xf7;
	
	
	
	/* 写时序:写时序过程中，WR写信号和D信号都是由stm32驱动 */
	FSMC_WriteTimingStructure.FSMC_AccessMode  				 = FSMC_AccessMode_A;
	//相当于WR信号高电平时间
	FSMC_WriteTimingStructure.FSMC_AddressHoldTime  		 = 0x0;
	
	FSMC_WriteTimingStructure.FSMC_AddressSetupTime  		 = 0xf;
	/*  */
	FSMC_WriteTimingStructure.FSMC_BusTurnAroundDuration  	 = 0x00;
	//FSMC_WriteTimingStructure.FSMC_CLKDivision  			 =
	FSMC_WriteTimingStructure.FSMC_DataLatency  			 = 0x0;
	//相当于WR信号低电平时间
	FSMC_WriteTimingStructure.FSMC_DataSetupTime  			 = 0x3;
	
	
	/* FSMC控制寄存器 */
	//该参数用于设置是否使能在同步传输模式下是否使能等待信号,在控制同步类型的NOR或PSRAM存储器时，存储器可以使用FSMC_NWAIT引脚通知STM32需要等待
	FSMC_NORSRAMInitStructure.FSMC_AsynchronousWait  		 = FSMC_AsynchronousWait_Disable;
	//突发访问模式：是指在发送一个初始地址后，可以连续访问多个数据单元，而不需要为每个数据单元单独发送地址，这种模式主要用于同步类型存储器，能显著提高数据传输效率
	//FSMC_BurstAccessMode_Enable： 在这种模式下，存储器可以在初始地址的基础上，自动连续读取或写入多个数据单元。
	//FSMC_BurstAccessMode_Disable：禁止突发访问，在这种模式下，每次访问都需要单独提供地址
	//突发访问模式通常适用于同类型的存储器(如同步NOR FLASH或PSRAM)，因为这些储存器支持在初始地址基础上的连续数据传输。
	//对于异步存储器(如SRAM)，突发访问模式通常不适用，因此应禁用。
	//在FSMC中，突发传输模式可以用于同步和异步两种访问方式。对于同步突发访问方式，FSMC将HCLK（系统时钟）分频后，发送给外部存储器作为同步时钟信号FSMC_CLK。
	//此时需要设置分频系数和等待延迟等参数。对于异步突发访问方式，FSMC主要设置地址建立时间、数据建立时间和地址保持时间等时序参数
	FSMC_NORSRAMInitStructure.FSMC_BurstAccessMode  		 = FSMC_BurstAccessMode_Disable;
	//FSMC_WrapMode用于控制在突发模式下如何处理非对齐的AHB（高级高性能总线）突发操作.在突发模式下，当FSMC接收到一个非对齐的AHB突发请求时，FSMC_WrapMode参数用于决定是否将该突发操作分割成2次线性操作。这样可以确保数据传输的连续性和稳定性，提高系统的性能和可靠性
	FSMC_NORSRAMInitStructure.FSMC_WrapMode  				 = FSMC_WrapMode_Disable;
	//是否使能写突发操作
	FSMC_NORSRAMInitStructure.FSMC_WriteBurst  				 = FSMC_WriteBurst_Disable;
	//是否允许NWEIT信号进入等待状态：当使能该功能后，在突发传输模式下，如果外部存储器需要更多时间来处理数据，
	//它可以通过NWAIT信号通知FSMC插入等待周期。这可以确保数据传输的可靠性，避免因为存储器响应速度不够快而导致的数据错误
	FSMC_NORSRAMInitStructure.FSMC_WaitSignal  				 = FSMC_WaitSignal_Disable;
	//该参数用于配置在突发传输模式时，等待信号是在等待状态之前的个数据周期有效还是在等待状态期间有效。
	//这涉及到等待信号的具体触发时机，需要根据存储器的时序特性来合理设置，以保证数据传输的正确性
	FSMC_NORSRAMInitStructure.FSMC_WaitSignalActive  		 = FSMC_WaitSignalActive_BeforeWaitState;
	
	//地址/数据复用使能：若设置为使能，那么地址的低 16位和数据将共用数据总线，仅对 NOR 和 PSRAM 有效，所以我们设置为默认值不复用
	FSMC_NORSRAMInitStructure.FSMC_DataAddressMux  			 = FSMC_DataAddressMux_Disable;
	FSMC_NORSRAMInitStructure.FSMC_ExtendedMode  			 = FSMC_ExtendedMode_Enable;
	FSMC_NORSRAMInitStructure.FSMC_MemoryDataWidth  		 = FSMC_MemoryDataWidth_16b;
	FSMC_NORSRAMInitStructure.FSMC_MemoryType  				 = FSMC_MemoryType_SRAM;
	
	FSMC_NORSRAMInitStructure.FSMC_Bank  					 = FSMC_Bank1_NORSRAM4;
	FSMC_NORSRAMInitStructure.FSMC_WriteOperation  			 = FSMC_WriteOperation_Enable;
	FSMC_NORSRAMInitStructure.FSMC_ReadWriteTimingStruct 	 = &FSMC_ReadWriteTimingStructure;
	FSMC_NORSRAMInitStructure.FSMC_WriteTimingStruct  		 = &FSMC_WriteTimingStructure;
	
	FSMC_NORSRAMInit(&FSMC_NORSRAMInitStructure);  //初始化FSMC配置
	FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM4, ENABLE);  // 使能BANK4 
	
}

/**
* @brief   发送命令
* @param   cmd:需要发送的命令
* @return  无返回值
* @details 
* @see 
*/
void LCD_WR_REG(u16 cmd)
{	
#if LCD_USE8BIT_MODEL
	LCD->LCD_REG = (cmd << 8);//左移，移除高位
#else 
	LCD->LCD_REG = cmd;
#endif
}

/**
* @brief   发送数据(像素点)
* @param   data:需要发送的像素点数据
* @return  无返回值
* @details 
* @see 
*/
void LCD_WR_DATA(u16 data)
{
#if LCD_USE8BIT_MODEL
	LCD->LCD_RAM = (data<<8);//左移，移除高位
#else 
	LCD->LCD_RAM = data;
#endif
}
/**
* @brief   发送命令和发送数据(指定点显示像素)
* @param   LCD_Reg:需要发送的命令
		   LCD_RegValue：需要显示的颜色数据
* @return  无返回值
* @details 
* @see 
*/
void LCD_WriteReg(u16 LCD_Reg, u16 LCD_RegValue)
{
#if LCD_USE8BIT_MODEL
	LCD->LCD_REG = LCD_Reg << 8;
	LCD->LCD_RAM = LCD_RegValue << 8;
#else
	LCD->LCD_REG = LCD_Reg;
	LCD->LCD_RAM = LCD_RegValue;
#endif
}

/**
* @brief   读取数据(像素点)
* @param   data:需要发送的像素点数据
* @return  无返回值
* @details 
* @see 
*/
u16 LCD_RD_DATA(void)
{
	vu16 data;
	data = LCD->LCD_RAM;//直接访问地址
#if LCD_USE8BIT_MODEL                            
	return data>>8;
#else 
	return data;
#endif
}

/**
* @brief   指定功能读数据：读系统参数比如ID号
* @param   cmd: 发送的指令
* @param   Rval:保存返回的数据，系统参数返回的有效字节为1字节
* @param   n:   读取参数返回的个数
* @return  无返回值
* @details 
* @see 
*/
//void LCD_ReadReg(u16 cmd, u8 *Rval, int n)
//{
//	LCD_WR_REG(cmd); 
//	while(n--)
//	{
//		*(Rval++) = LCD_RD_DATA();
//		delay_us(100);//！！！注意实际需要时间
//	}
//}

void LCD_ReadReg(u16 cmd, u8 *Rval, int n)
{
	LCD_WR_REG(cmd); 
	LCD_RD_DATA();
	LCD_RD_DATA();
	while(n--)
	{
		*(Rval++) = LCD_RD_DATA();
		delay_us(100);//！！！注意实际需要时间
	}
}
/**
* @brief   设置显示窗口
* @param   startx:起始列地址
* @param   starty:起始行地址
* @param   endx:  结束列地址
* @param   endy:  结束行地址
* @return  无返回值
* @details 
* @see 
*/
void LCD_SetWindows(u16 startx, u16 starty, u16 endx, u16 endy)
{
	
	LCD_WR_REG(0x2A);///< 设置列地址范围
	LCD_WR_DATA(startx >> 8);
	LCD_WR_DATA((u8)startx);
	LCD_WR_DATA(endx >> 8);
	LCD_WR_DATA((u8)endx);
	
	LCD_WR_REG(0x2B);///< 设置行地址范围
	LCD_WR_DATA(starty >> 8);
	LCD_WR_DATA((u8)starty);
	
	LCD_WR_DATA(endy >> 8);
	LCD_WR_DATA((u8)endy);
	
	LCD_WR_REG(lcddev.wramcmd);//开始写命令
}

/**
 * @brief 	设置帧扫描方向 MY MX MV ML BGR MH
 * @param 	direction:0 - 正常显示
					  1 -  
					  2 - 
					  3 - 
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_SetDirection(u8 direction)
{
	lcddev.setxcmd = 0x2A;
	lcddev.setycmd = 0X2B;
	lcddev.rramcmd = 0X2E;
	lcddev.wramcmd = 0X2C;
	
	if(USE_HORIZONTAL){   ///< 是否横屏显示
		lcddev.width  = LCD_MORE_PIXEL;
		lcddev.height = LCD_LESS_PIXEL;
	}
	else{
		lcddev.width  = LCD_LESS_PIXEL;
		lcddev.height = LCD_MORE_PIXEL;
	}
	
	switch(direction){
		case 0:
			LCD_WriteReg(0x36, (1<<3));///< 这里为什么需要将像素格式设置为BGR格式！！！！
			//LCD_WriteReg(0x36, 0);
		break;
		case 1:
			LCD_WriteReg(0x36, (1<<3)|(1<<5)|(1<<6));///< (1<<3)设置色彩格式
			break;
		case 2:
			LCD_WriteReg(0x36, (1<<3)|(1<<7)|(1<<4)|(1<<6));
			break;
		case 3:
			LCD_WriteReg(0x36, (1<<3)|(1<<7)|(1<<5)|(1<<4)); 
			break;

		default:break;
	}
}

/**
 * @brief 	设置光标
 * @param 	Xpos:光标横坐标
			Ypos:光标纵坐标
 * @return 	None
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_SetCursor(u16 Xpos, u16 Ypos)
{
	LCD_SetWindows(Xpos, Ypos, Xpos, Ypos);
}
/**
 * @brief 	简短描述函数的功能
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_Clear(u16 Color)
{
  unsigned int i; 
	u32 total_point = lcddev.width * lcddev.height;
	LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);   
	for(i=0;i<total_point;i++)
	{ 
#if LCD_USE8BIT_MODEL	
		LCD->LCD_RAM = Color;
		LCD->LCD_RAM = Color<<8;
#else
		LCD->LCD_RAM = Color;
#endif
	}
} 

/**
 * @brief 	LCD初始化
 * @param 	None
 * @return 	None
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void LCD_Init(void)
{
	FSMC_Init();
	delay_ms(50);
	//*************2.8inch ILI9341初始化**********//	
	LCD_WR_REG(0xCF);  
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0xC9);//C1 
	LCD_WR_DATA(0X30);
	LCD_WR_REG(0xED); 
	LCD_WR_DATA(0x64); 
	LCD_WR_DATA(0x03); 
	LCD_WR_DATA(0X12); 
	LCD_WR_DATA(0X81); 
	LCD_WR_REG(0xE8);  
	LCD_WR_DATA(0x85); 
	LCD_WR_DATA(0x10); 
	LCD_WR_DATA(0x7A); 
	LCD_WR_REG(0xCB);  
	LCD_WR_DATA(0x39); 
	LCD_WR_DATA(0x2C); 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x34); 
	LCD_WR_DATA(0x02); 
	LCD_WR_REG(0xF7);  
	LCD_WR_DATA(0x20); 
	LCD_WR_REG(0xEA);  
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x00); 
	LCD_WR_REG(0xC0);    //Power control 
	LCD_WR_DATA(0x1B);   //VRH[5:0] 
	LCD_WR_REG(0xC1);    //Power control 
	LCD_WR_DATA(0x00);   //SAP[2:0];BT[3:0] 01 
	LCD_WR_REG(0xC5);    //VCM control 
	LCD_WR_DATA(0x30); 	 //3F
	LCD_WR_DATA(0x30); 	 //3C
	LCD_WR_REG(0xC7);    //VCM control2 
	LCD_WR_DATA(0XB7); 
	LCD_WR_REG(0x36);    // Memory Access Control 
	LCD_WR_DATA(0x08); 
	LCD_WR_REG(0x3A);   
	LCD_WR_DATA(0x55); 
	LCD_WR_REG(0xB1);   
	LCD_WR_DATA(0x00);   
	LCD_WR_DATA(0x1A); 
	LCD_WR_REG(0xB6);    // Display Function Control 
	LCD_WR_DATA(0x0A); 
	LCD_WR_DATA(0xA2); 
	LCD_WR_REG(0xF2);    // 3Gamma Function Disable 
	LCD_WR_DATA(0x00); 
	LCD_WR_REG(0x26);    //Gamma curve selected 
	LCD_WR_DATA(0x01); 
	LCD_WR_REG(0xE0);    //Set Gamma 
	LCD_WR_DATA(0x0F); 
	LCD_WR_DATA(0x2A); 
	LCD_WR_DATA(0x28); 
	LCD_WR_DATA(0x08); 
	LCD_WR_DATA(0x0E); 
	LCD_WR_DATA(0x08); 
	LCD_WR_DATA(0x54); 
	LCD_WR_DATA(0XA9); 
	LCD_WR_DATA(0x43); 
	LCD_WR_DATA(0x0A); 
	LCD_WR_DATA(0x0F); 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x00); 		 
	LCD_WR_REG(0XE1);    //Set Gamma 
	LCD_WR_DATA(0x00); 
	LCD_WR_DATA(0x15); 
	LCD_WR_DATA(0x17); 
	LCD_WR_DATA(0x07); 
	LCD_WR_DATA(0x11); 
	LCD_WR_DATA(0x06); 
	LCD_WR_DATA(0x2B); 
	LCD_WR_DATA(0x56); 
	LCD_WR_DATA(0x3C); 
	LCD_WR_DATA(0x05); 
	LCD_WR_DATA(0x10); 
	LCD_WR_DATA(0x0F); 
	LCD_WR_DATA(0x3F); 
	LCD_WR_DATA(0x3F); 
	LCD_WR_DATA(0x0F); 
	LCD_WR_REG(0x2B); 
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x01);
	LCD_WR_DATA(0x3f);
	LCD_WR_REG(0x2A); 
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0x00);
	LCD_WR_DATA(0xef);	 
	LCD_WR_REG(0x11); //Exit Sleep
	delay_ms(120);
	LCD_WR_REG(0x29); //display on		
	
    LCD_SetDirection(0);///< 设置LCD显示方向
	LCD_LED = 1;      ///< 点亮背光	 
	LCD_Clear(WHITE); ///< 清全屏白色
}

/**
 * @brief 	画点
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 定点画点
 * @see 	参考的其他函数
 */
void LCD_DrawPoint(u16 x, u16 y)
{
	/* 1、设置坐标 */
	LCD_WR_REG(lcddev.setxcmd);
	LCD_WR_DATA(x>>8);
	LCD_WR_DATA(x & 0XFF);
	LCD_WR_REG(lcddev.setycmd);
	LCD_WR_DATA(y>>8);
	LCD_WR_DATA(y & 0XFF);
	/* 2、发送写指令 */
	LCD_WR_REG(lcddev.wramcmd);
	/* 3、写像素点 */
	LCD_WR_DATA(POINT_COLOR);
}

/**
 * @brief 	测试LCD显示功能：画直线
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void Test(u16 StartX, u16 StartY, u16 EndX, u16 EndY, u16 color) 
{
	/* 1、设置显示窗口 */
	LCD_SetWindows(StartX, StartY, EndX, EndY);
	/* 2、发送写指令*/
	//LCD_WR_REG(lcddev.wramcmd);
	/* 3、发送像素点数据 */
	int pixelTotal = EndY - StartY;
	for(int i = 0; i < pixelTotal; i++)
	{
		LCD_WR_DATA(color);
	}
}
void Lcd_WriteData_16Bit(u16 Data)//写16位数据
{
#if LCD_USE8BIT_MODEL	
	 LCD->LCD_RAM = Data;
	 LCD->LCD_RAM = Data<<8;
#else
	 LCD->LCD_RAM = Data;  
#endif
}
void LCD_Fill(u16 sx,u16 sy,u16 ex,u16 ey,u16 color)
{  	
	u16 i,j;			
	u16 width =  ex-sx+1; 		//得到填充的宽度
	u16 height = ey-sy+1;		//高度
	LCD_SetWindows(sx,sy,ex,ey);//设置显示窗口
	for(i=0;i < height;i++)
	{
		for(j=0;j<width;j++)
		Lcd_WriteData_16Bit(color);	//写入数据 	 
	}
	LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);//恢复窗口设置为全屏
}




