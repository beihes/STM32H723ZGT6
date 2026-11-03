/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-11-7      SummerGift   first version
 */

#ifndef __DRV_UASRT_H__

#define __DRV_UASRT_H__

#include <rtthread.h>
#ifdef RT_USING_SERIAL
#include <rthw.h>
#include <rtdevice.h>
#include "drv_config.h"
#include "config/uart_config.h"

#ifdef __cplusplus
extern "C"
{
#endif

#include <stm32h723xx.h>
#include <stm32h7xx_hal.h>
#include <string.h>
#include <stdlib.h>

#if (defined(SOC_SERIES_STM32L0) || defined(SOC_SERIES_STM32H7)) && defined(RT_SERIAL_USING_DMA)
#error "The STM32L0 and STM32H7 devices DO NOT support UART DMA feature."
#elif defined(RT_SERIAL_USING_DMA)
#include "dma_config.h"
#endif

#if defined(SOC_SERIES_STM32F0) || defined(SOC_SERIES_STM32F1) || defined(SOC_SERIES_STM32L4) \
    || defined(SOC_SERIES_STM32L0) || defined(SOC_SERIES_STM32L1) || defined(SOC_SERIES_STM32G0) || defined(SOC_SERIES_STM32G4)
#define DMA_INSTANCE_TYPE              DMA_Channel_TypeDef
#elif defined(SOC_SERIES_STM32F2) || defined(SOC_SERIES_STM32F4) || defined(SOC_SERIES_STM32F7) || defined(SOC_SERIES_STM32H7)
#define DMA_INSTANCE_TYPE              DMA_Stream_TypeDef
#endif /*  defined(SOC_SERIES_STM32F1) || defined(SOC_SERIES_STM32L4) */

#if defined(SOC_SERIES_STM32F1) || defined(SOC_SERIES_STM32L4) || defined(SOC_SERIES_STM32F2) \
    || defined(SOC_SERIES_STM32F4) || defined(SOC_SERIES_STM32L0) ||  defined(SOC_SERIES_STM32L1) \
    || defined(SOC_SERIES_STM32G0) || defined(SOC_SERIES_STM32G4)
#define UART_INSTANCE_CLEAR_FUNCTION    __HAL_UART_CLEAR_FLAG
#elif defined(SOC_SERIES_STM32F7) || defined(SOC_SERIES_STM32F0) || defined(SOC_SERIES_STM32H7)
#define UART_INSTANCE_CLEAR_FUNCTION    __HAL_UART_CLEAR_IT
#endif

#ifdef RT_SERIAL_USING_DMA
    /* --------------------------  DMA   config  -------------------------- */
#if defined(SOC_SERIES_STM32F0) || defined(SOC_SERIES_STM32F1) || defined(SOC_SERIES_STM32L0) \
    || defined(SOC_SERIES_STM32L4) || defined(SOC_SERIES_STM32G0) || defined(SOC_SERIES_STM32G4)
#define DMA_INSTANCE_TYPE              DMA_Channel_TypeDef
#elif defined(SOC_SERIES_STM32F2) || defined(SOC_SERIES_STM32F4) || defined(SOC_SERIES_STM32F7)\
    || defined(SOC_SERIES_STM32H7)
#define DMA_INSTANCE_TYPE              DMA_Stream_TypeDef
#endif /*  defined(SOC_SERIES_STM32F1) || defined(SOC_SERIES_STM32L4) */

    struct dma_config {
        DMA_INSTANCE_TYPE* Instance;
        rt_uint32_t dma_rcc;
        IRQn_Type dma_irq;

#if defined(SOC_SERIES_STM32F2) || defined(SOC_SERIES_STM32F4) || defined(SOC_SERIES_STM32F7)
        rt_uint32_t channel;
#endif

#if defined(SOC_SERIES_STM32L4) || defined(SOC_SERIES_STM32G0) || defined(SOC_SERIES_STM32G4)
        rt_uint32_t request;
#endif
    };
#endif

    /* stm32 config class */
    typedef struct stm32_uart_config {
        const char* name;
        USART_TypeDef* Instance;
        IRQn_Type irq_type;

#ifdef RT_SERIAL_USING_DMA
        struct dma_config* dma_rx;
        struct dma_config* dma_tx;
#endif
        const char* tx_pin_name;
        const char* rx_pin_name;
    }stm32_uart_config;

#if !defined(BSP_USING_UART1) && !defined(BSP_USING_UART2) && !defined(BSP_USING_UART3) && \
    !defined(BSP_USING_UART4) && !defined(BSP_USING_UART5) && !defined(BSP_USING_UART6) && \
    !defined(BSP_USING_UART7) && !defined(BSP_USING_UART8) && !defined(BSP_USING_LPUART1)
#error "Please define at least one BSP_USING_UARTx"
    /* this driver can be disabled at menuconfig -> RT-Thread Components -> Device Drivers */
#endif

    /* stm32 uart dirver class */
    typedef struct stm32_uart {
        UART_HandleTypeDef handle;
        struct stm32_uart_config* config;
#ifdef RT_SERIAL_USING_DMA
        struct {
            DMA_HandleTypeDef handle;
            rt_size_t last_index;
        } dma_rx;
        struct {
            DMA_HandleTypeDef handle;
        } dma_tx;
#endif
        rt_uint16_t uart_dma_flag;
        struct rt_serial_device serial;
    }stm32_uart;

    enum UART_Index {
#ifdef BSP_USING_UART1
        UART1_INDEX,
#endif
#ifdef BSP_USING_UART2
        UART2_INDEX,
#endif
#ifdef BSP_USING_UART3
        UART3_INDEX,
#endif
#ifdef BSP_USING_UART4
        UART4_INDEX,
#endif
#ifdef BSP_USING_UART5
        UART5_INDEX,
#endif
#ifdef BSP_USING_UART6
        UART6_INDEX,
#endif
#ifdef BSP_USING_UART7
        UART7_INDEX,
#endif
#ifdef BSP_USING_UART8
        UART8_INDEX,
#endif
#ifdef BSP_USING_LPUART1
        LPUART1_INDEX,
#endif
    };

    extern stm32_uart_config uart_config[];

    extern stm32_uart uart_obj[];

    void uart_isr(struct rt_serial_device* serial);

    int rt_hw_usart_init(void);

#ifdef __cplusplus
}
#endif

#endif

#endif