/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}


//// 定义一个结构体来存储从堆栈中提取的寄存器值
//typedef struct {
//    uint32_t r0;
//    uint32_t r1;
//    uint32_t r2;
//    uint32_t r3;
//    uint32_t r12;
//    uint32_t lr; // Link Register
//    uint32_t pc; // Program Counter
//    uint32_t psr;// Program Status Register
//} HardFaultRegs_t;
//// 寄存器全局变量，用于在调试器中查看
//volatile HardFaultRegs_t stacked_regs;
//volatile uint32_t cfsr_val;
//volatile uint32_t hfsr_val;
//volatile uint32_t dfsr_val;
//volatile uint32_t afsr_val;
//volatile uint32_t mmfar_val;
//volatile uint32_t bfar_val;
//volatile uint32_t stacked_sp; // 保存堆栈指针本身的值
// HardFault 处理函数
// 使用 __attribute__((naked)) 避免编译器生成额外的栈操作代码
//void HardFault_Handler(void) __attribute__((naked));
/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
	// 获取当前使用的堆栈指针 (MSP 或 PSP)
    // TST LR, #4 测试 LR 的 bit 2 (EXC_RETURN 的 bit 2)
    // 如果 bit 2 为 1，表示异常返回时使用 PSP；否则使用 MSP
	
	/* 	__asm volatile (	///< __asm volatile 是 GCC（GNU Compiler Collection）编译器提供的一种扩展语法，用于在 C 或 C++ 代码中嵌入汇编代码。它允许开发者直接编写汇编指令，从而实现对硬件的底层操作或优化性能关键的代码片段。
    "汇编代码块"			///< 要执行的汇编指令。
    : 输出操作数列表		///< 指定汇编代码输出的变量及其对应的约束条件。
    : 输入操作数列表		///< 指定汇编代码输入的变量及其对应的约束条件。
    : 修改的寄存器列表		///< 告知编译器，汇编代码块修改了哪些寄存器的值，以便编译器可以正确地进行寄存器分配和优化。
	); */
//    __asm volatile(
//        " TST LR, #4\n"         // Test bit 2 of LR: 0 = MSP, 1 = PSP
//        " ITE EQ\n"             // If-Then-Else based on EQ flag (result of TST)
//        " MRSEQ R0, MSP\n"      // EQ=1 (bit 2 is 0): Use MSP, move MSP to R0
//        " MRSNE R0, PSP\n"      // NE=0 (bit 2 is 1): Use PSP, move PSP to R0
//        " MOV %0, R0\n"         // Move the selected stack pointer to the C variable 'stacked_sp'
//        : "=r" (stacked_sp)     // Output operand: stacked_sp C variable 
//        :                       // Input operands: none
//        : "r0"                  // Clobbered registers: R0 is used internally
//    );


//	// 从获取的堆栈指针处加载寄存器值到结构体
//	// stacked_sp 现在指向 R0 的位置
//	stacked_regs.r0 = *((volatile uint32_t*)(stacked_sp + 0));
//	stacked_regs.r1 = *((volatile uint32_t*)(stacked_sp + 4));
//	stacked_regs.r2 = *((volatile uint32_t*)(stacked_sp + 8));
//	stacked_regs.r3 = *((volatile uint32_t*)(stacked_sp + 12));
//	stacked_regs.r12= *((volatile uint32_t*)(stacked_sp + 16));
//	stacked_regs.lr = *((volatile uint32_t*)(stacked_sp + 20));
//	stacked_regs.pc = *((volatile uint32_t*)(stacked_sp + 24));
//	stacked_regs.psr= *((volatile uint32_t*)(stacked_sp + 28));
//	// 读取故障状态寄存器
//	cfsr_val = (*((volatile uint32_t*)0xE000ED28));
//	hfsr_val = (*((volatile uint32_t*)0xE000ED2C)); // 注意：HFSR 地址是 0xE000ED2C
//	dfsr_val = (*((volatile uint32_t*)0xE000ED30));
//	afsr_val = (*((volatile uint32_t*)0xE000ED3C));
//	// 检查 MMFAR 和 BFAR 是否有效并读取
//	if (cfsr_val & (1 << 7)) { // MMARVALID bit in MMFSR
//	mmfar_val = (*((volatile uint32_t*)0xE000ED34));
//	} else {
//	mmfar_val = 0xFFFFFFFF; // 无效
//	}
//	if (cfsr_val & (1 << 15)) { // BFARVALID bit in BFSR
//	bfar_val = (*((volatile uint32_t*)0xE000ED38));
//	} else {
//	bfar_val = 0xFFFFFFFF; // 无效
//	}
//	// 在这里可以添加代码将这些变量的值通过串口、SWO 或其他方式打印出来
//	printf("HardFault!\n");
//	printf("SP = 0x%08X\n", stacked_sp);
//	printf("R0 = 0x%08X\n", stacked_regs.r0);
//	printf("R1 = 0x%08X\n", stacked_regs.r1);
    // ... (打印其他寄存器)
//     printf("PC = 0x%08X\n", stacked_regs.pc); // 出错指令的下一条地址
//     printf("LR = 0x%08X\n", stacked_regs.lr);
//     printf("PSR= 0x%08X\n", stacked_regs.psr);
//     printf("CFSR=0x%08X\n", cfsr_val);
//     printf("HFSR=0x%08X\n", hfsr_val);
//     printf("MMFAR=0x%08X\n", mmfar_val);
//     printf("BFAR=0x%08X\n", bfar_val);
//    // 设置一个断点在这里，或者进入无限循环等待调试器连接
//    __asm volatile("BKPT #0\n"); // Software breakpoint
    // 或者
    // while(1);
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
	  
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
//void SVC_Handler(void)
//{
//}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
//void PendSV_Handler(void)
//{
//}

///**
//  * @brief  This function handles SysTick Handler.
//  * @param  None
//  * @retval None
//  */
//void SysTick_Handler(void)
//{
//}

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
