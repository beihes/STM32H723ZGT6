/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-11-7      SummerGift   first version
 */

#include "../inc/drv_common.h"
#include "../inc/drv_clk.h"
#include "../inc/drv_gpio.h"
#include "../inc/drv_usart.h"
#include "board.h"

 // /**
 //  * This is the timer interrupt service routine.
 //  *
 //  */
 // void SysTick_Handler(void) {
 //     /* enter interrupt */
 //     rt_interrupt_enter();

 //     HAL_IncTick();
 //     rt_tick_increase();

 //     /* leave interrupt */
 //     rt_interrupt_leave();
 // }

void HAL_SuspendTick(void) {}

void HAL_ResumeTick(void) {}

/* re-implement tick interface for STM32 HAL */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority) {
    /* Return function status */
    return HAL_OK;
}

/**
 * This function will delay for some us.
 *
 * @param us the delay time of us
 */
void rt_hw_us_delay(rt_uint32_t us) {
    rt_uint32_t start, now, delta, reload, us_tick;
    start = SysTick->VAL;
    reload = SysTick->LOAD;
    us_tick = SystemCoreClock / 1000000UL;
    do {
        now = SysTick->VAL;
        delta = start > now ? start - now : reload + start - now;
    } while (delta < us_tick * us);
}
