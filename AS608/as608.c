#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "as608.h"
#include "usart2.h"
#include "fsmcRam.h"
#include "xpt2046.h"


u32 AS608Addr = 0XFFFFFFFF; //默认
extern QueueHandle_t xAS608_Queue;
extern TaskHandle_t JudgeStrTask_Handle;  
/************************************************************
  * @brief   PS_StaGPIO_Init
  * @param   NULL
  * @return  NULL
  * @author  Zhou Dan
  * @github  
  * @date    2024-xx-xx
  * @version v1.0
  * @note    初始化PA6为下拉输入--读取触摸感应状态(触摸感应时输出高电平信号)
  ***********************************************************/
void PS_StaGPIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	/* 开启时钟 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AS608_WAK, ENABLE);
	/* PA6引脚配置 */
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;///< 下拉输入 AS608 WAK信号线默认高电平有效，因此端口设置为下拉输入
	GPIO_InitStructure.GPIO_Pin   = AS608_WAK_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(AS608_WAK_PORT, &GPIO_InitStructure);
	/* 调用 GPIO_ResetBits(AS608_WAK_PORT, AS608_WAK_PIN); 的目的是确保在配置引脚为输入之前，这个引脚的状态是低电平（0）。
	尤其是在某些电路中，确保该引脚在切换到输入模式之前处于已知状态是很重要的。
	这样可以避免引脚在配置过程中处于不确定状态，从而引起未定义的行为。 
	通过在初始化时复位到低电平，可以确保设备按预期方式工作。*/
	GPIO_ResetBits(AS608_WAK_PORT,AS608_WAK_PIN);///< 主要是为了确保在进入输入状态之前，输出线的初始状态是低电平（0）	
}

/**
* @brief   串口发送单个数据
* @param   u8 data: 需要发送的数据
* @return  None
* @details 加上static关键词修饰，
* @see 
*/
static void AS608_SendData(u8 data)
{
	while((AS608_USARTx->SR & 0x40) == 0);
	AS608_USARTx->DR = data;
}
/**
* @brief   发送包头
* @param   None
* @return  None
* @details 所有的数据包都要加包头0xEF01
*/
static void SendHead(void)
{
	AS608_SendData(0xEF);
	AS608_SendData(0x01);
}

/**
* @brief   发送芯片地址
* @param   Addr:芯片地址
* @return  None
* @details 芯片默认地址为 AS608Addr -- 0XFFFFFFFF
*/
static void SendAddr(void){
	AS608_SendData(AS608Addr >> 24);
	AS608_SendData(AS608Addr >> 16);
	AS608_SendData(AS608Addr >> 8);
	AS608_SendData(AS608Addr);
}

/**
* @brief  发送包标识
* @param  u8 identifier: 包标识=01 命令包  包标识=02 数据包，且有后续包  包标识=08 最后一个数据包，即结束包
* @return None
* @details 
*/
static void SendIdentifier(u8 identifier){
	AS608_SendData(identifier);
}

/**
* @brief  发送包长度
* @param  u16 lenth
* @return None
* @details 
*/
static void SendLength(u16 lenth){
	AS608_SendData(lenth >> 8);
	AS608_SendData(lenth);
}
/**
* @brief  发送包指令
* @param 
* @return None
* @details 
*/
static void SendCmd(u8 cmd){
	AS608_SendData(cmd);
}
/**
* @brief 发送校验和
* @param 
* @return None
* @details 
*/
static void SendCheck(u16 check){
	AS608_SendData(check >> 8);
	AS608_SendData(check);
}

/**
* @brief  判断接收到的数据是否是应答包 JudgeStr
* @param  u16 waittime  等待时间
* @return None
* @details 
*/
//static u8 *JudgeStr(u32 waittime){
//	char *data;
//	u8 str[8];
//	str[0] = 0xef;
//	str[1] = 0x01;
//	str[2] = AS608Addr >> 24;
//	str[3] = AS608Addr >> 16;
//	str[4] = AS608Addr >> 8;
//	str[5] = AS608Addr;
//	str[6] = 0x07;
//	str[7] = '\0';
//	USART2_RX_STA = 0;
//	printf("JudgeStr\r\n");
//	while(--waittime)//2000
//	{
//		delay_ms(2);
//		if(USART2_RX_STA & 0x8000)//USART2_RX_STA
//		{
//			USART2_RX_BUF[USART2_RX_STA] = '\0';
//			USART2_RX_STA = 0;
//			data = strstr((const char*)USART2_RX_BUF, (const char*)str);///< 注意看函数的参数和返回值
//			if(data)
//				return (u8 *)data;///< strstr函数的返回值是char *类型，而data被定义为u8 *。在返回data时，使用(u8 *)data是为了将返回的char *指针转换为u8 *指针。这是因为函数的返回类型是u8 *，所以需要确保返回值的类型与函数声明中的返回类型一致。虽然在大多数情况下，char *和u8 *可以直接使用，但为了代码的清晰性和类型安全性，通常会进行显式转换。
//		}
//	}
//	return 0;
//}

/**
* @brief  AS608数据解析任务
* @param  u16 waittime  等待时间
* @return None
* @details 
*/
void vJudgeStr_Task(void* pvParameters){
	char *data;
	u8 str[8];
	uint32_t notify_val = 0;
//	unsigned portBASE_TYPE uxHighWaterMark;
	///const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	/*等待通知，无限期阻塞。参数pdTRUE表示函数退出前会清零通知值。这显然是用于替代二进制信号量的用法。需要注意的是，真实的程序一般不会无限期阻塞。*/
	/* 接收任务通知:
	* 并在接收到任务通知后，将任务通知的通知值清零，
	* 类似于二值信号量
	*/
	while(1)
	{
		notify_val = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);///永久阻塞：等待中断消息
		if (notify_val != 0)
		{
			str[0] = 0xef;
			str[1] = 0x01;
			str[2] = AS608Addr >> 24;
			str[3] = AS608Addr >> 16;
			str[4] = AS608Addr >> 8;
			str[5] = AS608Addr;
			str[6] = 0x07;
			str[7] = '\0';
			
//			printf("数据解析中...\r\n");
//			printf("USART2_RX_STA = %d\r\n", USART2_RX_STA);
			if(USART2_RX_STA & 0x8000)
			{
				USART2_RX_STA = 0;
				/* 解析数据 */
				taskENTER_CRITICAL();//关闭中断
				{
					//printf("USART2_RX_BUF = %s\r\n", USART2_RX_BUF);
					data = strstr((const char*)USART2_RX_BUF, (const char*)str);///< 注意看函数的参数和返回值
//					int i = sizeof(USART2_RX_BUF);
//					for(int j = 0; j < i; j++)
//					{
//						printf("USART2_RX_BUF[%d] = %x\r\n", j, USART2_RX_BUF[j]);
//					}
					if(data)
					{
//						printf("数据解析成功\r\n");
						/* 将解析好的数据发送至队列中供应用层使用 */
						xQueueSend(xAS608_Queue, &data, 0);
					}
					//else printf("数据解析失败\r\n");
				}
				taskEXIT_CRITICAL();
			}
//			uxHighWaterMark = uxTaskGetStackHighWaterMark(JudgeStrTask_Handle);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
//			printf("JudgeStr_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
		}
	}
}



/**
* @brief   录入图像 PS_GetImage
* @param   None
* @return  模块返回确认字
* @details 探测手指，探测到后录入指纹图像存于ImageBuffer。
*/
u8 PS_GetImage(void)
{
	u8 sum;
	u8 ensure;
	char *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x01);
	sum = 0x01 + 0x03 + 0x01;
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;	
}

/**
* @brief   生成特征 PS_GenChar
* @param   None
* @return  模块返回确认字
* @details 将 ImageBuffer 中的原始图像生成指纹特 征文件存于 CharBuffer1 或 CharBuffer2
*/
u8 PS_GenChar(u8 BufferID)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x04);
	SendCmd(0x02);
	AS608_SendData(BufferID);
	sum = 0x01 + 0x04 + 0x02 + BufferID;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;	
}

/**
* @brief   精确比对两枚指纹特征 PS_Match 
* @param   None
* @return  模块返回确认字
* @details 精确比对 CharBuffer1 与 CharBuffer2 中的 特征文件
*/
u8 PS_Match(void)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x03);
	sum = 0x01 + 0x03 + 0x03;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255		
	}
	return ensure;
	
}

/**
* @brief   搜索指纹 PS_Search  指令代码：04H
* @param   BufferID， StartPage(起始页)，PageNum（页数） 
* @return  确认字，页码（相配指纹模板）
* @details 以 CharBuffer1 或 CharBuffer2 中的特征文件搜索整个或部分指纹库。若搜索到，则返回页码。
*/
u8 PS_Search(u8 BufferID, u16 StartPage, u16 PageNum, SearchResult *p)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x08);
	SendCmd(0x04);
	AS608_SendData(BufferID);
	AS608_SendData(StartPage>>8);
	AS608_SendData(StartPage);
	AS608_SendData(PageNum>>8);
	AS608_SendData(PageNum);
	sum = 0x01 + 0x08 + 0x04 + BufferID 
	      + (StartPage>>8) + (u8)StartPage 
	      + (PageNum>>8) + (u8)PageNum;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
		{
			ensure = data[9];
			p->pageID = (data[10]<<8 + data[11]);
			p->mathscore = (data[12]<<8 + data[13]);
		}
		else
			ensure = 0xff;//255	
	}
	return ensure;	
}

/**
* @brief   合并特征/生成模板 PS_RegModel  指令代码：05H
* @param   None 
* @return  确认字
* @details 将CharBuffer1与CharBuffer2中的特征文件合并生成模板，结果存于CharBuffer1与CharBuffer2。
*/
u8 PS_RegModel(void)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x05);
	sum = 0x01 + 0x03 + 0x05;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;
}

/**
* @brief   储存模板 PS_StoreChar   指令代码：06H 
* @param   BufferID(缓冲区号)，PageID（指纹库位置号） 
* @return  确认字
* @details 将 CharBuffer1 或 CharBuffer2 中的模板文件存到 PageID 号flash 数据库位置。
*/
u8 PS_StoreChar(u8 BufferID, u16 pageID)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x06);
	SendCmd(0x06);
	AS608_SendData(BufferID);
	AS608_SendData(pageID>>8);
	AS608_SendData(pageID);
	sum = 0x01 + 0x06 + 0x06 + BufferID 
	      + (pageID>>8) + (u8)pageID;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255		
	}
	return ensure;
}

/**
* @brief   读出模板 PS_LoadChar   指令代码：07H 
* @param   BufferID(缓冲区号)，PageID（指纹库模板号） 
* @return  确认字
* @details 将 flash 数据库中指定 ID 号的指纹模板读入到模板缓冲 区 CharBuffer1 或 CharBuffer2
*/
u8 PS_LoadChar(u8 BufferID, u16 pageID)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x06);
	SendCmd(0x07);
	AS608_SendData(BufferID);
	AS608_SendData(pageID>>8);
	AS608_SendData(pageID);
	sum = 0x01 + 0x06 + 0x07 + BufferID 
	      + pageID>>8 + (u8)pageID;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255
	}
	return ensure;	
}

/**
* @brief   上传特征或模板 PS_UpChar 指令代码：08H 
* @param   BufferID(缓冲区号)
* @return  模块返回确认字
* @details 将特征缓冲区中的特征文件上传给上位机
*/
u8 PS_UpChar(u8 BufferID)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x04);
	SendCmd(0x08);
	AS608_SendData(BufferID);
	sum = 0x01 + 0x04 + 0x08 + BufferID;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);

	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;	
}

/**
* @brief   下载特征或模板 PS_DownChar 指令代码：09H
* @param   BufferID(缓冲区号)
* @return  模块返回确认字
* @details 上位机下载特征文件到模块的一个特征缓冲区
*/
u8 PS_DownChar(u8 BufferID)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x04);
	SendCmd(0x09);
	AS608_SendData(BufferID);
	sum = 0x01 + 0x04 + 0x09 + BufferID;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);

	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;	
}

/**
* @brief   上传图像 PS_UpImage 指令代码：0aH
* @param   None
* @return  模块返回确认字
* @details 将图像缓冲区中的数据上传给上位机
*/
u8 PS_UpImage(void)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x0a);
	sum = 0x01 + 0x03 + 0x0a;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);

	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255		
	}
	return ensure;	
}

/**
* @brief   下载图像 PS_DownImage 指令代码：0bH
* @param   None
* @return  模块返回确认字
* @details 上位机下载图像数据给模块
*/
u8 PS_DownImage(void)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x0b);
	sum = 0x01 + 0x03 + 0x0b;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);

	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255	
	}
	return ensure;
}

/**
* @brief   删除模板 PS_DeletChar 指令代码：0cH
* @param   PageID(指纹库模板号)，N 删除的模板个数。
* @return  模块返回确认字
* @details 删除 flash 数据库中指定 ID 号开始的 N 个指纹模板
*/
u8 PS_DeletChar(u16 PageID, u16 N)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x07);
	SendCmd(0x0c);
	AS608_SendData(PageID>>8);
	AS608_SendData(PageID);
	AS608_SendData(N>>8);
	AS608_SendData(N);
	sum = 0x01 + 0x07 + 0x0c 
	      + (PageID>>8) + (u8)PageID 
	      + (N>>8) + (u8)N;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255		
	}
	return ensure;	
}

/**
* @brief   清空指纹库 PS_Empty 指令代码：0dH
* @param   None
* @return  模块返回确认字
* @details 删除 flash 数据库中所有指纹模板
*/
u8 PS_Empty(void)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x0d);
	sum = 0x01 + 0x03 + 0x0d;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255
	}
	return ensure;	
}

/**
* @brief   写系统寄存器 PS_WriteReg 指令代码：0eH
* @param   寄存器序号4/5/6, 写寄存器内容
* @return  模块返回确认字
* @details 删除 flash 数据库中所有指纹模板
*/
u8 PS_WriteReg(u8 RegNum, u8 DATA)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x05);
	SendCmd(0x0e);
	AS608_SendData(RegNum);
	AS608_SendData(DATA);
	sum = 0x01 + 0x05 + 0x0E +RegNum + DATA;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255
//		if(ensure == 0)
//			//printf("\r\n设置参数成功！");
//		else
//			//printf("\r\n%s", EnsureMessage(ensure));
	}
	return ensure;
}
/**
* @brief   设置芯片地址 PS_SetChipAddr 指令代码：15H
* @param   None
* @return  模块返回确认字  
* @details 设置芯片地址
*/
u8 PS_SetChipAddr(u32 PS_addr)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x07);
	SendCmd(0x15);
	AS608_SendData(PS_addr>>24);
	AS608_SendData(PS_addr>>16);
	AS608_SendData(PS_addr>>8);
	AS608_SendData(PS_addr);
	sum = 0x01 + 0x07 + 0x15
	      + (PS_addr>>24) + (u8)(PS_addr>>16)
	      + (u8)(PS_addr>>8) + (u8)PS_addr;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	AS608Addr = PS_addr;  ///< 发送完指令，更换地址,保证在judgstr中对比的是一样的地址，因为应答包采用的是新地址
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255
		AS608Addr = PS_addr;
//		if(ensure == 0x00)
//		{
//			printf("\r\n芯片地址设置成功!");
//		}
//		else
//			printf("\r\n%s", EnsureMessage(ensure));
	}
	return ensure;	
}
/**
* @brief   写记事本 PS_WriteNotepad 指令代码：18H
* @param   NotePageNum(0~15),Byte32(要写入内容，32个字节)
* @return  模块返回确认字  
* @details 模块内部为用户开辟了 256bytes 的 FLASH 空间用于存放用户数据，该存储空间称为用户记事本，该记事本逻辑上被分成 16 个页，写记事本命令用于写入用户的 32bytes 数据到指定的记事本页。
           注意:写记事本某一页的时候，该页 32 字节的内容被整体写入，原来的内容被覆盖。
*/
u8 PS_WriteNotepad(u8 NotePageNum, u8 *Byte32)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	int temp;
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x24);
	SendCmd(0x18);
	AS608_SendData(NotePageNum);
	for(int i = 0; i < 32; i++)
    {
		AS608_SendData(Byte32[i]);
		temp += Byte32[i];
    }
	sum = 0x01 + 0x24 + 0x18
	      + NotePageNum + temp;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);

	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
			ensure = data[9];
		else
			ensure = 0xff;//255
	}
	return ensure;	
}

/**
* @brief   读记事本 PS_ReadNotepad 指令代码：19H
* @param   NotePageNum 指定读取页码 Byte32读到的用户信息
* @return  确认字 + 用户信息
* @details 读取 FLASH 用户区的 128bytes 数据
*/
u8 PS_ReadNotepad(u8 NotePageNum, u8 *Byte32)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x04);
	SendCmd(0x19);
	AS608_SendData(NotePageNum);
	sum = 0x01 + 0x04 + 0x19 + NotePageNum;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)              ///< 判断应答包的确认码，看是否录入成功
		{
			ensure = data[9];
			for(int i = 0; i < 32; i++)
			{
				Byte32[i] = data[10 + i];
			}
		}
		else
			ensure = 0xff;//255
	}
	return ensure;	
}

/**
* @brief   高速搜索 PS_HighSpeedSearch 指令代码：1bH
* @param   BufferID， StartPage(起始页)，PageNum（页数）
* @return  确认字，页码（相配指纹模板）
* @details 以 CharBuffer1 或 CharBuffer2 中的特征文件高速搜索整个或部分指纹库。若搜索到，则返回页码。 
           该指令对于的确存在于指纹库中，且登录时质量很好的指纹，会很快给出搜索结果。
*/
u8 PS_HighSpeedSearch(u8 BufferID, u16 StartPage, u16 PageNum, SearchResult *p)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x08);
	SendCmd(0x1b);
	AS608_SendData(BufferID);
	AS608_SendData(StartPage>>8);
	AS608_SendData(StartPage);
	AS608_SendData(PageNum>>8);
	AS608_SendData(PageNum);
	sum = 0x01 + 0x08 + 0x1b + BufferID
	      + (StartPage>>8) + (u8)StartPage
	      + (PageNum>>8) + (u8)PageNum;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data,xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)///< 判断应答包的确认码，看是否录入成功
		{
			ensure = data[9];
			p->pageID = data[10] << 8 + data[11];
			p->mathscore = data[12] << 8 + data[13];
		}
		else
			ensure = 0xff;//255
	}
	return ensure;	
}

/**
* @brief   读有效模板个数 PS_ValidTempleteNum 指令代码：1dH
* @param   u16 *ValidN
* @return  确认字，有效模板个数 ValidN
* @details 读有效模板个数
*/
u8 PS_ValidTempleteNum(u16 *ValidN)
{
	u8 sum;
	u8 ensure;
	u8 *data;
	const TickType_t xTicksToWait = pdMS_TO_TICKS(2000);///< 等待2s时间
	
	/* 1、发送指令 */
	SendHead();
	SendAddr();
	SendIdentifier(0x01);
	SendLength(0x03);
	SendCmd(0x1d);
	sum = 0x01 + 0x03 + 0xd ;///< 校验和是从包标识至校验和之间所有字节之和，超出 2 字节的进位忽略。	 
	SendCheck(sum);
	
	/* 2、等待AS608应答 */
	if(xQueueReceive(xAS608_Queue,&data, xTicksToWait) == pdPASS)///< 等2s时间 
	{
		if(data)///< 判断应答包的确认码，看是否录入成功
		{
			ensure = data[9];
			*ValidN = data[10] << 8 + data[11];
		}
		else
			ensure = 0xff;//255
//		if(ensure == 0x00)
//		{
//			printf("\r\n有效指纹个数=%d", (data[10] << 8) + data[11]);
//		}
//		else
//			printf("\r\n%s", EnsureMessage(ensure));
	}
	return ensure;	
}


/**
* @brief   确认字解析 EnsureMessage
* @param   u8 ensure 确认字
* @return  返回该确认字代表的含义
* @details 
*/
const char *EnsureMessage(u8 ensure)
{
  const char *p;
  switch(ensure)
  {
  case  0x00:
    p = "       OK       ";
    break;
  case  0x01:
    p = " 数据包接收错误 ";
    break;
  case  0x02:
    p = "传感器上没有手指";
    break;
  case  0x03:
    p = "录入指纹图像失败";
    break;
  case  0x04:
    p = " 指纹太干或太淡 ";
    break;
  case  0x05:
    p = " 指纹太湿或太糊 ";
    break;
  case  0x06:
    p = "  指纹图像太乱  ";
    break;
  case  0x07:
    p = " 指纹特征点太少 ";
    break;
  case  0x08:
    p = "  指纹不匹配    ";
    break;
  case  0x09:
    p = " 没有搜索到指纹 ";
    break;
  case  0x0a:
    p = "   特征合并失败 ";
    break;
  case  0x0b:
    p = "地址序号超出范围";
  case  0x10:
    p = "  删除模板失败  ";
    break;
  case  0x11:
    p = " 清空指纹库失败 ";
    break;
  case  0x15:
    p = "缓冲区内无有效图";
    break;
  case  0x18:
    p = " 读写FLASH出错  ";
    break;
  case  0x19:
    p = "   未定义错误   ";
    break;
  case  0x1a:
    p = "  无效寄存器号  ";
    break;
  case  0x1b:
    p = " 寄存器内容错误 ";
    break;
  case  0x1c:
    p = " 记事本页码错误 ";
    break;
  case  0x1f:
    p = "    指纹库满    ";
    break;
  case  0x20:
    p = "    地址错误    ";
    break;
  default :
    p = " 返回确认码有误 ";
    break;
  }
  return p;
}


/**
* @brief   显示确认码错误信息 ShowErrMessage
* @param   u8 ensure 确认字
* @return  None
* @details 
*/
void ShowErrMessage(u8 ensure)
{
  //OLED_ShowCH(5,0,(u8*)EnsureMessage(ensure));
	//printf("error: %d\r\n",ensure);
}

/**
* @brief   录指纹/添加指纹
* @param   None
* @return  None
* @details 
如何实现操作流程：在录入指纹过程中正常的是每一次都录入完成，并且两次录入对比结果一致，则可以直接进入下一步
还要考虑现实其他因素：该操作并不是真的想录入指纹，只是点进来看一下：那么在录入指纹过程中，如果超过5次未录入指纹，则退出本次录指纹程序
*/
void Add_FR(void)
{
	u8 i = 0; 		  ///< 记录没录入指纹的次数，超过10次退出录指纹操作
	u8 ensure = 0;	  ///< 记录发送指令后的确认码
	int ID_NUM = 0;    ///< 该指纹ID号设置
	u8 processnum = 0;///< 录指纹程序的步骤
	u32 last_finger_time = xTaskGetTickCount(); // 记录开始录指纹时间
	Display_ClearScreen(2,140,240-1,170-1,WHITE);	
	while(1)
	{
		switch(processnum)
		{
			case 0:
				i++;
			    Display_DrawText(2,150,"please verify the finger!",16,1);
			    vTaskDelay(pdMS_TO_TICKS(1000));
			    ensure = press_FR();
				if(ensure == 1)
				{
					i=0;
					Display_ClearScreen(2,150,240-1,170-1,WHITE);
//					Display_DrawText(2,150,"the finger!",16,1);
					processnum = 1;
					//vTaskDelay(pdMS_TO_TICKS(1000));
				}
				break;
			case 1:
				i++;
				Display_ClearScreen(2,150,240-1,170-1,WHITE);
				Display_DrawText(2,150,"please input the first finger!",16,1);
			    vTaskDelay(pdMS_TO_TICKS(1000));
				/* 获取第1个指纹图像 */
				ensure = PS_GetImage();
				if(ensure == 0x00)
				{
					/* 提取指纹特征放在第1个特征缓冲区内 */
					ensure = PS_GenChar(CharBuffer1);
					/* 获取第1个指纹图像成功 */
					if(ensure == 0x00)
					{
						Display_ClearScreen(2,150,240-1,170-1,WHITE);
						Display_DrawText(2,150,"the first finger is normal    ",16,1);
						i = 0;
						processnum = 2; ///< 跳到第二步
					}
					else Display_ClearScreen(2,150,240-1,170-1,WHITE);
					/* 获取第1个指纹图像失败 */
					//else ShowErrMessage(ensure);
				}
				break;
			case 2:
				i++;
				Display_ClearScreen(2,140,240-1,170-1,WHITE);
				Display_DrawText(2,150,"please input the second finger!",16,1);
			    vTaskDelay(pdMS_TO_TICKS(1000));
				/* 获取第2个指纹图像 */
				ensure = PS_GetImage();
				if(ensure == 0x00)
				{
					/* 提取指纹特征放在第二个特征缓冲区内 */
					ensure = PS_GenChar(CharBuffer2);
					if(ensure == 0x00)
					{
						Display_ClearScreen(2,150,240-1,170-1,WHITE);
						Display_DrawText(2,150,"the second finger is normal    ",16,1);
						i = 0;
						processnum = 3;///< 跳到第三步
					}
				}
				break;
			case 3:
				/* 精确对比两次指纹特征 */
				ensure = PS_Match();
				if(ensure == 0x00)
				{
					processnum = 4;///< 跳到第四步
				}
				else 
				{
					i = 0;
					processnum = 0;///< 跳回第一步
				}
				vTaskDelay(pdMS_TO_TICKS(500));
				break;
			case 4:
				/* 生成指纹模版 */
				ensure = PS_RegModel();
				if(ensure == 0x00)
				{
					processnum = 5;///< 跳到第五步
				}
				else 
				{
					processnum = 0;///< 跳回第一步
				}
				vTaskDelay(pdMS_TO_TICKS(1000));
				break;
			case 5:///< 设置指纹ID号/或者根据esp8266设置指纹ID号：0 ~99
				Display_ClearScreen(2,150,240-1,170-1,WHITE);
				Display_DrawText(2,150,"please input the finger ID",16,1);
			
				vTaskDelay(pdMS_TO_TICKS(5000));
			
				ID_NUM = TP_Get_keynum(0, 200);
				
				ensure = PS_StoreChar(CharBuffer2, ID_NUM); //储存模板 ID号
				if(ensure == 0x00)
				{
					i=5;
					Display_ClearScreen(2,150,240-1,170-1,WHITE);
					Display_DrawText(2,150,"the finger add is sucess",16,1);
					vTaskDelay(pdMS_TO_TICKS(500));
					Display_ClearScreen(2,150,240-1,200-1,WHITE);
					processnum = 0;
					return;//break 语句只能终止它所处的最近的循环或 switch 结构。如果嵌套了多个循环或switch，break只影响最内层的那个。
				}
				else
				{
					Display_DrawText(2,150,"the finger add is fail",16,1);
					Display_ClearScreen(2,150,240-1,200-1,WHITE);
					//ShowErrMessage(ensure);
					i = 0;
					processnum = 0;///< 跳回第一步
				}
				break;
		}
		if(i >= 5) 
		{
			Display_ClearScreen(2,150,240-1,170-1,WHITE);
			break;
		}
	}
}

/**
* @brief   刷指纹：获取指纹图像 - 生成指纹特征 - 搜索指纹
* @param   None
* @return  None
* @details 
*/
u8 press_FR(void)
{
	u8 ensure;
	SearchResult search;
	/* 获取指纹图像 */
	ensure = PS_GetImage();
	if(ensure == 0x00)
	{
		/* 生成指纹特征 */
		ensure = PS_GenChar(CharBuffer1);
		if(ensure == 0x00)
		{
			/* 搜索指纹 */
			ensure = PS_HighSpeedSearch(CharBuffer1, 0, 99, &search);
			/* 开锁成功 */
			if(ensure == 0x00)
			{ 
				return 1;
			}
			else 
			{
				return 0;
			}
		}
	}
	return 0;
}


