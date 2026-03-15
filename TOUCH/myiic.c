#include "myiic.h"

/**
 * @brief 	模拟IIC初始化信号线
 * @param 	None
 * @return 	None
 * @details 数据线和时钟线都是采用推挽输出模式
 * @see 	None
 */
void IIC_Init(void) 
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;//推挽输出
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_6|GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	GPIO_SetBits(GPIOC, GPIO_Pin_6 | GPIO_Pin_7);///< 空闲时拉高时钟线和信号线
}


/**
 * @brief 	IIC起始信号
 * @param 	None
 * @return 	None
 * @details 产生IIC通信起始信号：当时钟线处于高电平时，拉低数据线，产生起始信号
 * @see 	None
 */
void IIC_Start(void) 
{
	SDA_OUT();
	IIC_SCL = 1;
	IIC_SDA = 1;
	delay_us(4);
	
	IIC_SDA = 0;
	delay_us(4);
	IIC_SCL = 0;///< 钳住I2C总线，准备发送或接收数据:数据在时钟线低的时候放入到数据总线上
}

/**
 * @brief 	IIC通信停止信号
 * @param 	None
 * @return 	None
 * @details 产生IIC通信停止信号：当时钟线处于高电平时，拉高数据线，产生停止信号
 * @see 	None
 */
void IIC_Stop(void) 
{
	SDA_OUT();//sda线输出
	IIC_SDA = 0;
	delay_us(4);
	IIC_SCL = 1;
	delay_us(4);
	IIC_SDA = 1;
	delay_us(4);
	IIC_SCL = 0;
}


/**
 * @brief 	IIC通信应答
 * @param 	ack: 0-应答  1-非应答
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void IIC_Ack(void) 
{
	SDA_OUT();
	IIC_SCL = 0;
	delay_us(2);
	
	IIC_SDA = 0;
	delay_us(2);
	
	IIC_SCL = 1;
	delay_us(2);
	IIC_SCL = 0;
}

/**
 * @brief 	IIC通信非应答
 * @param 	ack: 0-应答  1-非应答
 * @return 	返回值
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void IIC_NAck(void) 
{
	SDA_OUT();
	IIC_SCL = 0;///<SCL低电平时主机将数据放到SDA线上
	
	
	IIC_SDA = 1;
	delay_us(2);
	IIC_SCL = 1;///<SCL高电平时从机读取数据
	delay_us(2);
	IIC_SCL = 0;
}

/**
 * @brief 	IIC通信接收应答
 * @param 	None
 * @return 	1-接收应答信号失败 0-接收应答信号成功
 * @details None
 * @see 	None
 */
u8 IIC_Wait_Ack(void) 
{
	u8 ucErrTime=0;
	SDA_IN();//SDA设置为输入    等待应答：主机释放SDA总线，总线变为高阻态
	IIC_SCL=0;
	delay_us(2);
	IIC_SDA=1;///< 释放SDA线
	delay_us(2);	   
	IIC_SCL=1;
	delay_us(2);	 
	while(READ_SDA)///< 等待从机应答信号   1-非应答  0-应答
	{
		ucErrTime++;
		if(ucErrTime > 250)///< 超时未接收到应答信号，发出停止信号，传输出现问题
		{
			//printf("I2C Ack Timeout! Check connections.\r\n");
			IIC_Stop();
			return 1;
		}
	}
	//printf("I2C Ack Received.\r\n");
	IIC_SCL=0;///< 时钟输出0 	    接收到应答继续写数据
	return 0;  
}

/**
 * @brief 	IIC发送一个字节数据
 * @param 	data：需要发送的数据
 * @return 	None
 * @details SCL低电平期间，主机将数据位依次放到SDA总线上(高位先行)，然后释放SCL，从机高电平期间读取数据，高电平期间数据不能变
 * @see 	None
 */
void IIC_Send_Byte(u8 data) 
{
	u8 t;
	SDA_OUT();
	IIC_SCL = 0;
	for(t=0;t<8;t++)
	{
		IIC_SDA = (data&0x80) >>7;
		data <<= 1;//发送数据高位先行
		
		delay_us(2);
		IIC_SCL = 1;
		delay_us(2);
		IIC_SCL = 0;
		delay_us(2);
	}
}


/**
 * @brief 	IIC通信读取一个字节数据
 * @param 	ack:是否发送应答
 * @return 	读取到的数据
 * @details 主机释放SDA控制权：SDA回到高电平；读取一个字节的数据后，根据需要发送应答：如果从机未接收到主机的应答，主动释放SDA控制权
 * @see 	None
 */
u8 IIC_Read_Byte(unsigned char ack) 
{
	u8 i,receive = 0;
	SDA_IN();//SDA设置为输入
	IIC_SDA = 1;///< 主机释放SDA控制权
	for(i = 0;i < 8;i++)
	{
		IIC_SCL = 0;
		delay_us(2);
		IIC_SCL = 1;
		receive <<= 1;
		receive |= (u8)READ_SDA;
		delay_us(1);
	}
	if(!ack)
		IIC_NAck();
	else 
		IIC_Ack();
	return receive;
}
