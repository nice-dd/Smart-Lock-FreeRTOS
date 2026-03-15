#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdbool.h>

#include "delay.h"
//#include "usart.h"
#include "as608.h"
#include "tim2.h"
#include "fsmcRam.h"
#include "display.h"
#include "xpt2046.h"
#include "hc05.h"
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h" 
#include "list.h"
#include "timers.h"
#include "croutine.h"
#include "semphr.h"
#include "PWM.h" 
#include "key.h" 


/* 按键表:指针数组--数组的元素为字符串 */
const u8* kbd_menu[12] = {"1","2","3","4","5","6","7","8","9","*","0","#"};


///< -----------------------------------------------------------------------------------------任务相关定义

/* 任务优先级 */

///< 低优先级
#define START_TASK_PRIO 			0 	
	
#define PASSWORD_TASK_PRIO 	    	1///< 密码认证任务：每个200个时钟（200ms）节拍查询一次 
///< 与中断相关：中高优先级，保证实时性

#define CHANGEPASSWORD_TASK_PRIO 	3///< 修改密码按键处理任务：阻塞等待--中断  
#define FINGERADD_TASK_PRIO 		3///< 添加指纹按键中断处理任务：阻塞等待--中断

#define FINGERPRINT_TASK_PRIO 		2///< 指纹认证任务：阻塞等待串口解析任务的数据 
#define BLUETOOTH_TASK_PRIO 		2///< 蓝牙认证任务：阻塞等待--中断  
#define JUDGESTR_TASK_PRIO 			3///< AS608串口中断数据解析任务：阻塞等待--AS608中断--数据解析任务

#define DISPLAY_TASK_PRIO 			4///< 操作流程提示任务：阻塞等待--优先级高且短，显示任务(显示相应提示信息)
#define LOCKCONTROL_TASK_PRIO 		5///< 门锁控制任务：阻塞等待--高优先级，实时响应开门 

///< 看门狗最高优先级：保证系统稳定
#define FEEDDOG_TASK_PRIO 			5



/* 任务堆栈：以字为单位!!!!! */
#define START_TASK_STK				128	///< 字  90
#define BLUETOOTH_TASK_STK			128	///< 字  
#define LOCKCONTROL_TASK_STK	    128	///< 字  62 
#define FINGERPRINT_TASK_STK		128	///< 字  78
#define JUDGESTR_TASK_STK		    128	///< 字  72
#define PASSWORD_TASK_STK		    128	///< 字  33
#define FINGERADD_TASK_STK		    128	///< 字 
#define CHANGEPASSWORD_TASK_STK		128	///< 字  100
#define DISPLAY_TASK_STK		    64	///< 字 
//#define FEEDDOG_TASK_STK		    64	///< 字 

/* 任务句柄 */
TaskHandle_t StartTask_Handle;		 
TaskHandle_t FingerPrint_Handle;	
TaskHandle_t BluetoothTask_Handle;	 
TaskHandle_t PasswordTask_Handle;   
TaskHandle_t LockControlTask_Handle; 
TaskHandle_t JudgeStrTask_Handle;  
TaskHandle_t FeedDogTask_Handle;
TaskHandle_t FingerAddTask_Handle;
TaskHandle_t ChangePasswordTask_Handle;
TaskHandle_t xDisplayTaskHandle;

/* 任务函数声明 */
void vStart_Task(void* pvParameters);       

void vFingerPrint_Task(void *pvParameters);  
void vBluetooth_Task(void* pvParameters);     
void vPassword_Task(void* pvParameters);	  
void vLockControl_Task(void* pvParameters);  
void vJudgeStr_Task(void* pvParameters);
void vFingerAdd_Task(void *pvParameters);   ///< 添加指纹函数
void vChangePassword_Task(void* Parameters);///< 密码修改函数
void vDisplayTask(void *pvParameters);		///< 显示函数
//static void vFeedDog_Task(void *pvParameters);

/* 队列相关信息 */

#define AUTHRESULT_QUEUE_LENGTH      5	///< 队列长度AuthResult
#define AS608_QUEUE_LENGTH   	     5 
#define DISPLAY_QUEUE_LENGTH         5 


QueueHandle_t xAuthResultQueue;		///< 认证结果消息队列
QueueHandle_t xAS608_Queue;    		///< 指纹认证消息队列
QueueHandle_t xDisplayQueue;   		///< 显示任务消息队列

///< SemaphoreHandle_t xDisplayMutex;///< 显示任务互斥信号量


/* 认证类型枚举 */
typedef enum {
    AUTH_TYPE_HC05,
    AUTH_TYPE_FINGERPRINT,
    AUTH_TYPE_PASSWORD
} AuthType_t;

/**@struct 认证结果结构体
 * @brief  为了统一传递不同认证方式的结果等，定义一个通用的认证结果结构体，包含以下字段：
 *			-认证类型（区分RFID/指纹/密码）
 *			-认证状态（成功/失败）
 *			-用户唯一标识（如UID、指纹ID、用户ID）
 *			-时间戳（可选，用于记录操作时间） 
 * @details 结构体的详细描述
 */
typedef struct {
    AuthType_t type;       ///< 认证方式
    bool is_success;       ///< 认证是否成功
    uint32_t user_id;      ///< 用户唯一ID（如RFID的UID、指纹模板ID）
    uint32_t timestamp;    ///< 认证时间戳（可选，用系统滴答计数）
} AuthResult_t;




int main(void){
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);///< 中断优先级分组:全部抢占优先级
  systick_init();			   ///< systick初始化
  USART_PrintInit(9600);       ///< 上位机打印测试--串口3
  PS_StaGPIO_Init();	       ///< AS608触摸信号线
  EXTI_Key_Init();
  LCD_Init();                  ///< 显示屏初始化
  tp_dev.init();               ///< 触摸屏初始化
  AS608_Usart_Init(57600);     ///< AS608初始化--串口2	
  HC05_Usart_Init(38400);      ///< 初始化蓝牙--串口4
  PWM_Init();
  password_manager_init();
  Load_Keyboard(0,200,(u8**)kbd_menu);///< 加载键盘
  
  while (1){ 
	  //函数名的前缀是返回值类型、在哪个文件定义--xTaskCreate函数x表示返回值类型为BaseType_t，Task表示在Task文件中定义的  
	  xTaskCreate(  (TaskFunction_t)vStart_Task,	    ///< 指向任务函数的指针
					(const char *  )"Start_Task",       ///< 任务名，最大长度为 configMAX_TASK_NAME_LEN
					(uint16_t      )START_TASK_STK,     ///< 任务堆栈大小， 单位：字（注意，单位不是字节）
					(void *        )NULL,				///< 传递给任务函数的参数
					(UBaseType_t   )START_TASK_PRIO,	///< 任务优先级，最大值为(configMAX_PRIORITIES-1) 0-31
					(TaskHandle_t *)&StartTask_Handle   ///< 任务句柄，任务成功创建后，会返回任务句柄。任务句柄就是任务的任务控制块
				 );  
	  vTaskStartScheduler();             				///< 开启任务调度 

	  while(1){  
		// 调度器启动后不会执行到这里
	}
  }                                     
}
/* 启动任务函数：创建各任务模块 */
void vStart_Task(void* pvParameters){
	
	unsigned portBASE_TYPE uxHighWaterMark;
	taskENTER_CRITICAL();///< 进入临界区：关闭中断，否则任务一创建就会运行，不会进行任务切换，退出临界区后才会开始任务调度 
	BaseType_t xReturn;
	
	/* 创建队列 */
	xAuthResultQueue = xQueueCreate(AUTHRESULT_QUEUE_LENGTH, sizeof(AuthResult_t));
	configASSERT(xAuthResultQueue != NULL); ///< 断言确保队列创建成功
	
	xAS608_Queue = xQueueCreate(AS608_QUEUE_LENGTH, sizeof(char*));
	configASSERT(xAS608_Queue != NULL); 
	
	xDisplayQueue = xQueueCreate(DISPLAY_QUEUE_LENGTH, sizeof(Display_msg_t));
	configASSERT(xDisplayQueue != NULL);  
	/* 创建互斥信号量 */
//	xDisplayMutex = xSemaphoreCreateMutex();
//	configASSERT(xDisplayMutex != NULL);
	/* 创建指纹解锁任务 */
	xReturn = xTaskCreate((TaskFunction_t )vFingerPrint_Task,     ///< 任务函数
						  (const char*    )"FingerPrint", 		  ///< 任务名称
				          (uint16_t       )FINGERPRINT_TASK_STK,  ///< 任务堆栈大小
				          (void*          )NULL, 			      ///< 传入给任务函数的参数
				          (UBaseType_t    )FINGERPRINT_TASK_PRIO, ///< 任务优先级
				          (TaskHandle_t*  )&FingerPrint_Handle);  ///< 任务句柄
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建蓝牙解锁任务 */
	xReturn = xTaskCreate((TaskFunction_t )vBluetooth_Task,     
						  (const char*    )"Bluetooth", 		
				          (uint16_t       )BLUETOOTH_TASK_STK,  
				          (void*          )NULL, 			    
				          (UBaseType_t    )BLUETOOTH_TASK_PRIO,	
				          (TaskHandle_t*  )&BluetoothTask_Handle);  
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建密码解锁任务 */
	xReturn = xTaskCreate((TaskFunction_t )vPassword_Task,       
						  (const char*    )"Password", 		     
				          (uint16_t       )PASSWORD_TASK_STK,    
				          (void*          )NULL, 			    
				          (UBaseType_t    )PASSWORD_TASK_PRIO,	 
				          (TaskHandle_t*  )&PasswordTask_Handle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
						  
	/* 创建密码修改任务 */
	xReturn = xTaskCreate((TaskFunction_t )vChangePassword_Task,       
						  (const char*    )"ChangePassword", 		     
				          (uint16_t       )CHANGEPASSWORD_TASK_STK,    
				          (void*          )NULL, 			    
				          (UBaseType_t    )CHANGEPASSWORD_TASK_PRIO,	 
				          (TaskHandle_t*  )&ChangePasswordTask_Handle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建锁控制任务 */
	xReturn = xTaskCreate((TaskFunction_t )vLockControl_Task,       
						  (const char*    )"LockControl", 		    
				          (uint16_t       )LOCKCONTROL_TASK_STK,   
				          (void*          )NULL, 			        
				          (UBaseType_t    )LOCKCONTROL_TASK_PRIO,	
				          (TaskHandle_t*  )&LockControlTask_Handle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建锁数据解析任务 */
	xReturn = xTaskCreate((TaskFunction_t )vJudgeStr_Task,      
						  (const char*    )"JudgeStr", 		    
				          (uint16_t       )JUDGESTR_TASK_STK,    
				          (void*          )NULL, 			        
				          (UBaseType_t    )JUDGESTR_TASK_PRIO,	
				          (TaskHandle_t*  )&JudgeStrTask_Handle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建添加指纹任务 */
	xReturn = xTaskCreate((TaskFunction_t )vFingerAdd_Task,       
						  (const char*    )"FingerAdd", 		  
				          (uint16_t       )FINGERADD_TASK_STK,    
				          (void*          )NULL, 			      
				          (UBaseType_t    )FINGERADD_TASK_PRIO,	
				          (TaskHandle_t*  )&FingerAddTask_Handle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
	/* 创建显示任务 */
	xReturn = xTaskCreate((TaskFunction_t )vDisplayTask,       
						  (const char*    )"Display", 		  
				          (uint16_t       )DISPLAY_TASK_STK,    
				          (void*          )NULL, 			      
				          (UBaseType_t    )DISPLAY_TASK_PRIO,	
				          (TaskHandle_t*  )&xDisplayTaskHandle);
	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
//	/* 创建喂狗任务 */
//	xReturn = xTaskCreate((TaskFunction_t )vFeedDog_Task,       
//						  (const char*    )"FeedDog", 		  
//				          (uint16_t       )FEEDDOG_TASK_STK,    
//				          (void*          )NULL, 			      
//				          (UBaseType_t    )FEEDDOG_TASK_PRIO,	
//				          (TaskHandle_t*  )&FeedDogTask_Handle);
//	configASSERT(xReturn != NULL); ///< 断言确保任务创建成功
						  
	uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
	printf("Start_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
	vTaskDelete(NULL);						  
	taskEXIT_CRITICAL();
}
/* 指纹认证任务 */
void vFingerPrint_Task(void *pvParameters){
	unsigned portBASE_TYPE uxHighWaterMark;
	while(1)
	{
		/* 1.等待用户触发 */
		if(PS_Sta)
		{
			/* 2.采集指纹并对比(与预存的模板库) */
			u8 finger_success = press_FR();///< 返回匹配的模版ID(0表示失败)
			/* 3.封装认证结果 */
			if(finger_success == 1)
			{
				AuthResult_t auth_result = {
				.type = AUTH_TYPE_FINGERPRINT,
				.is_success = (finger_success == 1),
				.user_id = finger_success,
				.timestamp = xTaskGetTickCount()
				};
				/* 4.认证结果发送到队列（非阻塞模式，避免任务卡死） */
				xQueueSend(xAuthResultQueue, &auth_result, 0);// 0表示不等待
				
				uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
			    printf("Fingerprint_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
			}
		}

		vTaskDelay(pdMS_TO_TICKS(200)); // 等待用户操作:FreeRTOS 的延时函数 vTaskDelay() 接收的参数是 系统节拍数 而非毫秒数：假设 configTICK_RATE_HZ = 1000（即 1ms 产生 1 个节拍），则 pdMS_TO_TICKS(200) 会转换为 200 个节拍
	}
}


/* 添加指纹任务 */
void vFingerAdd_Task(void *pvParameters){
	unsigned portBASE_TYPE uxHighWaterMark;
	uint32_t notify_val = 0;	
	while(1){
		/* 1.等待获得key1中断通知消息*/
		//LCD_Fill(2,140,240-1,170-1,WHITE);
		notify_val = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);//参数1：pdTRUE：把通知值清零 pdFALSE：如果通知值大于 0，则把通知值减一    参数2：如果通知值为0--则可以阻塞  大于0--任务从阻塞态变为就绪态
		if(notify_val != 0){
			Add_FR();
			Display_ClearScreen(2,140,240-1,170-1,WHITE);
			uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
		    printf("FingerAdd_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
		}
		
	}
}

void vBluetooth_Task(void* pvParameters){
	unsigned portBASE_TYPE uxHighWaterMark;
	uint32_t notify_val = 0; 
	while(1){
		/* 1.等待获得蓝牙解锁消息*/
		notify_val = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);//参数1：pdTRUE：把通知值清零 pdFALSE：如果通知值大于 0，则把通知值减一    参数2：如果通知值为0--则可以阻塞  大于0--任务从阻塞态变为就绪态
		if(notify_val != 0){
			taskENTER_CRITICAL();///< 进入临界区：访问蓝牙数据缓冲区--屏蔽中断
			{
				if(UART4_RX_STA & 0x8000)
				{
					UART4_RX_STA = 0;///< 清除本次接收
					/* 2.验证蓝牙解锁消息*/
					char* str = strstr((const char*)UART4_RX_BUF, "LOCK");
					/* 3.认证成功，记录认证结果*/
					if(str != NULL)
					{
						AuthResult_t auth_result = {
						.type = AUTH_TYPE_HC05,
						.is_success = 1,
						.user_id = 0,
						.timestamp = xTaskGetTickCount()
						};
					    /* 4.认证结果发送到队列（非阻塞模式，避免任务卡死） */
						xQueueSend(xAuthResultQueue, &auth_result, 0);
					}
				}
			}
			taskEXIT_CRITICAL();
			uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
			printf("Bluetooth_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
		}
		vTaskDelay(pdMS_TO_TICKS(200));
	}
}
void vPassword_Task(void* pvParameters){
	unsigned portBASE_TYPE uxHighWaterMark;
	char password[PASSWORD_LENGTH];
	
	while(1){
		Display_ClearScreen(80+1,170+1,240-1,200-1,WHITE);
		/* 1.用户密码输入 */
		if(get_password(password)){
			if(verify_password(password)){
				/* 2.密码输入正确--封装认证结果 */
				AuthResult_t auth_result = {
					.type = AUTH_TYPE_PASSWORD,
					.is_success = 1,
					.user_id = 0,
					.timestamp = xTaskGetTickCount()
				};
				/* 3.认证结果发送到队列（非阻塞模式，避免任务卡死） */
				xQueueSend(xAuthResultQueue, &auth_result, 0);
				uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
			    printf("Password_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
			}
		}
		vTaskDelay(pdMS_TO_TICKS(200));
	}
}


/**
 * @brief 	更改密码任务
 * @param 	none
 * @return 	修改密码成功
 * @details 详细描述函数的功能
 * @see 	参考的其他函数
 */
void vChangePassword_Task(void* Parameters){
	char password[PASSWORD_LENGTH];
	unsigned portBASE_TYPE uxHighWaterMark;
	uint32_t notify_val = 0;
	u8 cnt = 0;
	while(1){
		LCD_Fill(2,140,240-1,170-1,WHITE);
		///< 1、等待key2按键中断通知修改密码
		notify_val = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		if(notify_val != 0){
			cnt = 0;
			while(cnt < 3){
				///< 1、输入旧密码并验证
				Display_ClearScreen(2,140,240-1,170-1,WHITE);
				Display_DrawText(2,150,"please input old password:",16,1);
				vTaskDelay(pdMS_TO_TICKS(1000));
				if(get_password(password))
				{
					if(verify_password(password))
					{
						///< 2、写入新密码
						Display_ClearScreen(2,140,240-1,170-1,WHITE);
						Display_DrawText(2,150,"please input new password:",16,1);
						vTaskDelay(pdMS_TO_TICKS(1000));
						if(get_password(password))
						{
							u8 cnt2 = 0;
							char mima[PASSWORD_LENGTH];
							while(cnt2 < 3)
							{
								Display_ClearScreen(2,140,240-1,170-1,WHITE);
								Display_DrawText(2,150,"please input new password agin:",16,1);
								vTaskDelay(pdMS_TO_TICKS(1000));
								if(get_password(mima))
								{
									///< 验证新密码
									if(!(strncmp((const char*)password, (const char*)mima, PASSWORD_LENGTH) == 0))
									{
										cnt2++;///< 连续输错3次，则退出修改密码
										Display_ClearScreen(2,140,240-1,170-1,WHITE);
										Display_DrawText(2,150,"the new password is wrong!",16,1);
									}
									else
									{
										cnt = 3;
										cnt2 = 3;
										Display_ClearScreen(2,140,240-1,170-1,WHITE);
										Display_DrawText(2,150,"change the password is sucess!",16,1);
										TP_Save_Password(password);///< 3、检查新密码长度，存储新密码
										LCD_Fill(2,140,240-1,170-1,WHITE);
										break;
									}
								}	
							}
							break;
						}
					}
					else
					{
						cnt++;///< 连续输错3次，则退出修改密码
						Display_DrawText(2,150,"the old password is wrong",16,1);
					}
				}
				else 
				{
					cnt++;   
				    Display_DrawText(2,150,"the password is wrong",16,1);
				}				
		    }
			Display_ClearScreen(2,140,240-1,170-1,WHITE);
	    }
		uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
		printf("ChangePassword_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
		vTaskDelay(pdMS_TO_TICKS(200));
    }
}


void vLockControl_Task(void* pvParameters){
	unsigned portBASE_TYPE uxHighWaterMark;
	AuthResult_t received_result;
	const TickType_t xTicksToWait =pdMS_TO_TICKS(200);
	while(1){
		/* 1.从队列中接收认证结果（阻塞等待，直到有数据到达） */
		if(xQueueReceive(xAuthResultQueue, &received_result, portMAX_DELAY) == pdTRUE){
			/* 2.根据认证结果执行开锁操作 */
			if(received_result.is_success){
				// 成功：开锁（控制舵机开门）
				Servo_SetAngle(180);//事件接收成功，舵机旋转180度，开门
				vTaskDelay(pdMS_TO_TICKS(500)); ///< 保持开锁2秒
				Servo_SetAngle(0);//舵机回到初始状态                
			}
			/* 3. 可选：记录日志（通过另一个队列发送至Log_Upload_Task） */
            //Log_Event(received_result.type, received_result.user_id, received_result.is_success);
			/* 查看当前任务栈的调用深度 */
		}
		uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
		printf("Lockcontrol_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
		//vTaskDelay(pdMS_TO_TICKS(200));
	}
}


// 消息类型定义
#define MSG_CLEAR_SCREEN   0
#define MSG_DRAW_TEXT      1
#define MSG_DRAW_RECT      2

void vDisplayTask(void *pvParameters)
{
    Display_msg_t msg; 
    for(;;)
    {
        // 等待显示消息
        if(xQueueReceive(xDisplayQueue, &msg, portMAX_DELAY) == pdTRUE)
        {
			switch(msg.msg_type)
            {
                 case MSG_CLEAR_SCREEN:
                    LCD_Fill(msg.sx,msg.sy,msg.ex,msg.ey,msg.color);break;
                 case MSG_DRAW_TEXT:
					LCD_ShowString(msg.sx,msg.sy,msg.str,msg.size,msg.mode);break;
                 case MSG_DRAW_RECT:break;// 更新特定区域
            }
        }
    }
}


//#include "wdog.h"
static void vFeedDog_Task(void *pvParameters)
{
	static portTickType xLastWakeTime;
	unsigned portBASE_TYPE uxHighWaterMark;
	vIWdg_Init(3000);
	xLastWakeTime = xTaskGetTickCount();
	for (;;)
	{
		IWDG_Feed();
		
		vTaskDelayUntil(&xLastWakeTime, 1000/portTICK_RATE_MS);//每隔1s中喂狗一次
		uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);///< 获取任务堆栈的历史最小剩余空间（即 “高水位线”）-- 栈的最大消耗量
		printf("FeedDog_Task剩余栈空间是:%d.\r\n", uxHighWaterMark);
	}
}

