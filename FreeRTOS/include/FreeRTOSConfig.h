/*
    FreeRTOS V9.0.0 - Copyright (C) 2016 Real Time Engineers Ltd.
    All rights reserved

    VISIT http://www.FreeRTOS.org TO ENSURE YOU ARE USING THE LATEST VERSION.

    This file is part of the FreeRTOS distribution.

    FreeRTOS is free software; you can redistribute it and/or modify it under
    the terms of the GNU General Public License (version 2) as published by the
    Free Software Foundation >>>> AND MODIFIED BY <<<< the FreeRTOS exception.

    ***************************************************************************
    >>!   NOTE: The modification to the GPL is included to allow you to     !<<
    >>!   distribute a combined work that includes FreeRTOS without being   !<<
    >>!   obliged to provide the source code for proprietary components     !<<
    >>!   outside of the FreeRTOS kernel.                                   !<<
    ***************************************************************************

    FreeRTOS is distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
    FOR A PARTICULAR PURPOSE.  Full license text is available on the following
    link: http://www.freertos.org/a00114.html

    ***************************************************************************
     *                                                                       *
     *    FreeRTOS provides completely free yet professionally developed,    *
     *    robust, strictly quality controlled, supported, and cross          *
     *    platform software that is more than just the market leader, it     *
     *    is the industry's de facto standard.                               *
     *                                                                       *
     *    Help yourself get started quickly while simultaneously helping     *
     *    to support the FreeRTOS project by purchasing a FreeRTOS           *
     *    tutorial book, reference manual, or both:                          *
     *    http://www.FreeRTOS.org/Documentation                              *
     *                                                                       *
    ***************************************************************************

    http://www.FreeRTOS.org/FAQHelp.html - Having a problem?  Start by reading
    the FAQ page "My application does not run, what could be wrong?".  Have you
    defined configASSERT()?

    http://www.FreeRTOS.org/support - In return for receiving this top quality
    embedded software for free we request you assist our global community by
    participating in the support forum.

    http://www.FreeRTOS.org/training - Investing in training allows your team to
    be as productive as possible as early as possible.  Now you can receive
    FreeRTOS training directly from Richard Barry, CEO of Real Time Engineers
    Ltd, and the world's leading authority on the world's leading RTOS.

    http://www.FreeRTOS.org/plus - A selection of FreeRTOS ecosystem products,
    including FreeRTOS+Trace - an indispensable productivity tool, a DOS
    compatible FAT file system, and our tiny thread aware UDP/IP stack.

    http://www.FreeRTOS.org/labs - Where new FreeRTOS products go to incubate.
    Come and try FreeRTOS+TCP, our new open source TCP/IP stack for FreeRTOS.

    http://www.OpenRTOS.com - Real Time Engineers ltd. license FreeRTOS to High
    Integrity Systems ltd. to sell under the OpenRTOS brand.  Low cost OpenRTOS
    licenses offer ticketed support, indemnification and commercial middleware.

    http://www.SafeRTOS.com - High Integrity Systems also provide a safety
    engineered and independently SIL3 certified version for use in safety and
    mission critical applications that require provable dependability.

    1 tab == 4 spaces!
*/


#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "sys.h"
#include "usart.h"
/* 针对不同的编译器调用不同的stdint.h文件 */
#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
    #include <stdint.h>
    extern uint32_t SystemCoreClock;
#endif

/* 断言 */
#define vAssertCalled(char,int) printf("Error:%s,%d\r\n",char,int)
#define configASSERT(x) if((x)==0) vAssertCalled(__FILE__,__LINE__)

/***************************************************************************************************************/
/*                                        FreeRTOS基础配置选项                                              */
/***************************************************************************************************************/
#define configUSE_PREEMPTION					1                       ///< 1--使用抢占式内核  0--使用协程
#define configUSE_TIME_SLICING					1						///< 1--使能时间片调度(默认是使能的)

#define configUSE_PORT_OPTIMISED_TASK_SELECTION	1                       ///< 1--启用特殊方法来选择下一个要运行的任务:一般是硬件计算前导零指令，如果所使用的MCU没有这些硬件指令的话此宏应该设置为0！*/

#define configUSE_TICKLESS_IDLE					1                       ///< 1--启用低功耗tickless模式  2--自定义 tickless 低功耗模式的实现
#define configUSE_QUEUE_SETS					1                       ///< 1--启用队列

#define configCPU_CLOCK_HZ						(SystemCoreClock)       ///< CPU频率
#define configSYSTICK_CLOCK_HZ                  (configCPU_CLOCK_HZ / 8)///< F1才打开，F4,F7都是关闭的：定义systick时钟频率，当systick时钟频率与内核时钟频率不同时才可以定义
#define configTICK_RATE_HZ						(1000)                  ///< 时钟节拍频率，这里设置为1000，周期就是1ms，中断频率
#define configMAX_PRIORITIES					(32)                    ///< 可使用的最大优先级
#define configMINIMAL_STACK_SIZE				((unsigned short)130)   ///< 空闲任务使用的堆栈大小（单位大小：字word）
#define configMAX_TASK_NAME_LEN					(16)                    ///< 任务名字字符串长度

#define configUSE_16_BIT_TICKS					0                       ///< 系统节拍计数器变量数据类型: 1--16位  0--32位
                                                                        ///< 1--表示为16位无符号整形  0--表示为32位无符号整形

#define configIDLE_SHOULD_YIELD					1                       ///< 1--空闲任务放弃CPU使用权给其他同优先级的用户任务
#define configUSE_TASK_NOTIFICATIONS            1                       ///< 1--开启任务通知功能，默认开启：使能任务间能进行消息传递，包括信号量、事件标志组和消息邮箱，默认
#define configUSE_MUTEXES						1                       ///< 1--使用互斥信号量

#define configQUEUE_REGISTRY_SIZE				8                       ///< 不为0时表示启用队列记录，具体的值是可以记录的队列和信号量最大数目。
#define configCHECK_FOR_STACK_OVERFLOW			0                       ///< 大于0时启用堆栈溢出检测功能，如果使用此功能
                                                                        ///< 用户必须提供一个栈溢出钩子函数，如果使用的话
                                                                        ///< 此值可以为1或者2，因为有两种栈溢出检测方法。
#define configUSE_RECURSIVE_MUTEXES				1                       ///< 1--使用递归互斥信号量
#define configUSE_MALLOC_FAILED_HOOK			0                       ///< 1--使用内存申请失败钩子函数
#define configUSE_APPLICATION_TASK_TAG			0                       
#define configUSE_COUNTING_SEMAPHORES			1                       ///< 1--使用计数信号量

/***************************************************************************************************************/
/*                                FreeRTOS与内存申请有关配置选项                                                */
/***************************************************************************************************************/
#define configSUPPORT_DYNAMIC_ALLOCATION        1                       ///< 支持动态内存申请
#define configTOTAL_HEAP_SIZE					((size_t)(20*1024))     ///< 系统所有总的堆大小  总堆栈大小

/***************************************************************************************************************/
/*                                FreeRTOS与钩子函数有关的配置选项                                              */
/***************************************************************************************************************/
#define configUSE_IDLE_HOOK						0                       ///< 1，使用空闲钩子；0，不使用 回调函数
#define configUSE_TICK_HOOK						0                       ///< 1，使用时间片钩子；0，不使用

/***************************************************************************************************************/
/*                                FreeRTOS与运行时间和任务状态收集有关的配置选项                                 */
/***************************************************************************************************************/
#define configGENERATE_RUN_TIME_STATS	        0                       ///< 为1时启用运行时间统计功能  
#define configUSE_TRACE_FACILITY				1                       ///< 为1启用可视化跟踪调试
#define configUSE_STATS_FORMATTING_FUNCTIONS	1                       ///< 与宏configUSE_TRACE_FACILITY同时为1时会编译下面3个函数
                                                                        ///< prvWriteNameToBuffer(),vTaskList(),vTaskGetRunTimeStats()                                                                        
/***************************************************************************************************************/
/*                                FreeRTOS与协程有关的配置选项                                                  */
/***************************************************************************************************************/
#define configUSE_CO_ROUTINES 			        0                       ///< 为1时启用协程，启用协程以后必须添加文件croutine.c
#define configMAX_CO_ROUTINE_PRIORITIES         ( 2 )                   ///< 协程的有效优先级数目

/***************************************************************************************************************/
/*                                FreeRTOS与软件定时器有关的配置选项                                            */
/***************************************************************************************************************/
#define configUSE_TIMERS				        1                               ///< 为1时启用软件定时器
#define configTIMER_TASK_PRIORITY		        (configMAX_PRIORITIES-1)        ///< 软件定时器优先级
#define configTIMER_QUEUE_LENGTH		        5                               ///< 软件定时器队列长度
#define configTIMER_TASK_STACK_DEPTH	        (configMINIMAL_STACK_SIZE*2)    ///< 软件定时器任务堆栈大小

/***************************************************************************************************************/
/*                                FreeRTOS可选函数配置选项：使能或失能                                                 */
/***************************************************************************************************************/
#define INCLUDE_xTaskGetSchedulerState          1                       
#define INCLUDE_vTaskPrioritySet		        1
#define INCLUDE_uxTaskPriorityGet		        1
#define INCLUDE_vTaskDelete				        1
#define INCLUDE_vTaskCleanUpResources	        1
#define INCLUDE_vTaskSuspend			        1
#define INCLUDE_vTaskDelayUntil			        1
#define INCLUDE_vTaskDelay				        1
#define INCLUDE_eTaskGetState			        1
#define INCLUDE_xTimerPendFunctionCall	        1
#define INCLUDE_uxTaskGetStackHighWaterMark     1

/***************************************************************************************************************/
/*                                FreeRTOS与中断有关的配置选项                                                  */
/***************************************************************************************************************/
#ifdef __NVIC_PRIO_BITS
	#define configPRIO_BITS       		__NVIC_PRIO_BITS
#else
	#define configPRIO_BITS       		4                  
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY			15	///< 用于设置systick和pendsv的中断--中断最低优先级--保证系统任务切换不会阻塞系统其他中断的响应
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY	5   ///< FreeRTOS可管理的最高中断优先级 

/* 反应到硬件上：stm32优先级配置的低4位是没用的，采用的是MSB，高位对齐策略--此宏配置为最低中断优先级在中断优先级配置寄存器高 4 位 */
#define configKERNEL_INTERRUPT_PRIORITY 		( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )///< 最低优先级的高4位表现	
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 	( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )///< FreeRTOS 可管理的最高优先级的中断
/* 利用BASEPRI寄存器的特点：
	   屏蔽低于某一阈值的中断，不能中断，触发了也不会响应。当设置为0时，则不关闭任何中断--因此freertos关中断就是往此寄存器写入值，屏蔽相应的中断 */

/***************************************************************************************************************/
/*                                FreeRTOS与中断服务函数有关的配置选项                                          */
/***************************************************************************************************************/
#define xPortPendSVHandler 		PendSV_Handler  ///< 汇编实现xPortPendSVHandler和vPortSVCHandler中断服务函数
#define vPortSVCHandler 		SVC_Handler

#endif /* FREERTOS_CONFIG_H */

