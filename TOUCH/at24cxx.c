#include "at24cxx.h"

/**
 * @brief 	AT24Cxx初始化
 * @param 	None
 * @return 	None
 * @details None
 * @see 	None
 */
void AT24CXX_Init(void) 
{
	IIC_Init();
}


/**
 * @brief 	指定地址读单个数据
 * @param 	WriteAddr：指定的内存地址
 * @return 	读取的数据
 * @details None
 * @see 	None
 */
u8 AT24CXX_ReadOneByte(u16 WriteAddr) 
{
	u8 temp;
	IIC_Start();
	if(EE_TYPE>AT24C16)
	{
		IIC_Send_Byte(0XA0);
		IIC_Wait_Ack();
		IIC_Send_Byte(WriteAddr>>8);
	}
	else
	{
		IIC_Send_Byte(0XA0 +((WriteAddr/256)<<1));
	}
	IIC_Wait_Ack();
	IIC_Send_Byte(WriteAddr%255);
	IIC_Wait_Ack();
	IIC_Stop();
	
	IIC_Start();
	IIC_Send_Byte(0XA1);///< 当前地址读
	IIC_Wait_Ack();
	temp = IIC_Read_Byte(0);
	IIC_Stop();
	
	return temp;
}

/**
 * @brief 	指定地址读取多个数据
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
u32 AT24CXX_ReadLenByte(u16 ReadAddr, u8 Len) 
{
	u8 t;
	u32 temp=0;//32位的中间变量
	for(t=0;t<Len;t++)
	{
		temp <<= 8;//先读取高位地址数据（IIC数据高位先行）
		temp += AT24CXX_ReadOneByte(ReadAddr + Len-t-1);		   
	}
	return temp;	
}


/**
 * @brief 	指定地址写1个数据数据
 * @param 	WriteAddr:指定内存地址写
 * @param 	DataToWrite:需要写入的数据
 * @return 	None
 * @details 如果设备内存大于AT24C16，其内存地址由两个字节组成，不占用设备地址位;0XA0-指定地址写  0XA1-指定地址读
 * @see 	None
 */
void AT24CXX_WriteOneByte(u16 WriteAddr,u8 DataToWrite) 
{
	IIC_Start();
	if(EE_TYPE>AT24C16)
	{
		IIC_Send_Byte(0XA0);///< 设备地址
		IIC_Wait_Ack();
		IIC_Send_Byte(WriteAddr>>8);///< 内存地址高8位
	}
	else
	{
		IIC_Send_Byte(0XA0 + ((WriteAddr/256)<<1));
	}
	IIC_Wait_Ack();
	IIC_Send_Byte(WriteAddr%255);///< 内存地址低8位
	IIC_Wait_Ack();
	IIC_Send_Byte(DataToWrite);
	IIC_Wait_Ack();
	IIC_Stop();
	delay_ms(10);
}

/**
 * @brief 	指定地址写多个数据
 * @param 	第一个输入参数
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void AT24CXX_WriteLenByte(u16 WriteAddr,u32 DataToWrite,u8 Len)//指定地址写多个数据
{  	
	u8 t;
	for(t=0;t<Len;t++)
	{
		AT24CXX_WriteOneByte(WriteAddr+t,(DataToWrite>>(8*t))&0xff);
	}												    
}

/**
 * @brief 	检查AT24CXX是否能正常读写
 * @param 	None
 * @return 	0-检查成功  1-检查失败
 * @details 本次检查，确保硬件的读写功能正常，以防止在后续的使用出现过程中数据存储或读取错误。这种检查通常在系统初始化阶段进行，以确保硬件的正常工作。
 * @see 	None
 */
u8 AT24CXX_Check(void)
{
	u8 temp;
	temp = AT24CXX_ReadOneByte(255);///< 避免每次开机都写AT24CXX	
	if(temp==0X55)return 0;		   
	else							///< 排除第一次初始化的情况
	{
		AT24CXX_WriteOneByte(255,0X55);
	    temp = AT24CXX_ReadOneByte(255);
		if(temp==0X55)return 0;
	}
	return 1;											  
}
