/*
 * Copyright (c) 2006-2026, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-17     RealThread   first version
 */

#include <rtthread.h>
#include "../inc/board.h"
#include <drv_common.h>
#include "drv_clk.h"
#include "drv_gpio.h"
#include "drv_usart.h"
#include "drv_spi.h"

#ifndef RT_WEAK
#define RT_WEAK rt_weak
#endif

#define RT_HEAP_SIZE (300 * 1024)
static rt_uint8_t rt_heap[RT_HEAP_SIZE] __attribute__((section(".RAM_D1"), aligned(8)));

void SystemClock_Config();
void MPU_Config(void);

#ifdef RT_USING_FINSH
#include <finsh.h>
static void reboot(uint8_t argc, char** argv) {
    rt_hw_cpu_reset();
}
MSH_CMD_EXPORT_ALIAS(reboot, reboot, Reboot System);
#endif /* RT_USING_FINSH */

/* SysTick configuration */
void rt_hw_systick_init(void) {
    HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq() / RT_TICK_PER_SECOND);
    HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);
    HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
}

#define DBG_TAG "board"
// #define DBG_LVL DBG_LOG
#include <rtdbg.h>

void Clock_Information(void) {
    LOG_D("System Clock information");
    LOG_D("SYSCLK_Frequency = %d", HAL_RCC_GetSysClockFreq());
    LOG_D("HCLK_Frequency   = %d", HAL_RCC_GetHCLKFreq());
    LOG_D("PCLK1_Frequency  = %d", HAL_RCC_GetPCLK1Freq());
    LOG_D("PCLK2_Frequency  = %d", HAL_RCC_GetPCLK2Freq());
}

void hw_board_init() {
    MPU_Config();
#ifdef USE_SCB_EnableICache
    /* Enable I-Cache---------------------------------------------------------*/
    SCB_EnableICache();
#endif

#ifdef USE_SCB_EnableDCache
    /* Enable D-Cache---------------------------------------------------------*/
    SCB_EnableDCache();
#endif

    HAL_Init();
    /* enable interrupt */
    __set_PRIMASK(0);
    SystemClock_Config();
    /* disbale interrupt */
    __set_PRIMASK(1);
    SystemCoreClockUpdate();
    rt_hw_systick_init();

    /* Pin driver initialization is open by default */
#ifdef RT_USING_PIN
    rt_hw_pin_init();
#endif

    /* USART driver initialization is open by default */
#ifdef RT_USING_SERIAL
    rt_hw_usart_init();
#endif
}

void rt_hw_board_init() {

    /* Heap initialization */
#if defined(RT_USING_HEAP)
    rt_system_heap_init((void*)rt_heap, (void*)(rt_heap + sizeof(rt_heap)));
#endif

    hw_board_init();

    /* Set the shell console output device */
#if defined(RT_USING_DEVICE) && defined(RT_USING_CONSOLE)
    rt_console_set_device(RT_CONSOLE_DEVICE_NAME);
#endif

    Clock_Information();

    /* Board underlying hardware initialization */
#ifdef RT_USING_COMPONENTS_INIT
    rt_components_board_init();
#endif
}