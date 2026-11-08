/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-12-22     zylx         first version
 */

#ifndef __OCTOSPI_CONFIG_H__
#define __OCTOSPI_CONFIG_H__

#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef BSP_USING_OCTOSPI1
#ifndef OCTOSPI1_BUS_CONFIG
#define OCTOSPI1_BUS_CONFIG                                     \
    {                                                          \
        .Instance = OCTOSPI1,                                  \
        .name="octospi1",\
    }
#endif /* OCTOSPI1_BUS_CONFIG */
#endif /* BSP_USING_OCTOSPI1 */

#ifdef BSP_OCTOSPI1_USING_DMA
#ifndef OCTOSPI1_DMA_CONFIG
#define OCTOSPI1_DMA_CONFIG                                     \
    {                                                          \
        .Instance = QSPI_DMA_INSTANCE,                         \
        .Init.Channel  = QSPI_DMA_CHANNEL,                     \
        .Init.Direction = DMA_PERIPH_TO_MEMORY,                \
        .Init.PeriphInc = DMA_PINC_DISABLE,                    \
        .Init.MemInc = DMA_MINC_ENABLE,                        \
        .Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE,       \
        .Init.MemDataAlignment = DMA_MDATAALIGN_BYTE,          \
        .Init.Mode = DMA_NORMAL,                               \
        .Init.Priority = DMA_PRIORITY_LOW                      \
    }
#endif /* OCTOSPI1_DMA_CONFIG */
#endif /* BSP_OCTOSPI1_USING_DMA */

#ifdef BSP_USING_OCTOSPI2
#ifndef OCTOSPI2_BUS_CONFIG
#define OCTOSPI2_BUS_CONFIG                                     \
    {                                                          \
        .Instance = OCTOSPI2,                                  \
        .name="octospi2",\
    }
#endif /* OCTOSPI2_BUS_CONFIG */
#endif /* BSP_USING_OCTOSPI2 */

#ifdef __cplusplus
}
#endif

#endif /* __OCTOSPI_CONFIG_H__ */
