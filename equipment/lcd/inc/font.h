/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    lcd.h
  * @brief   This file contains all the function prototypes for
  *          the lcd.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
  /* USER CODE END Header */
  /* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __APP_DRIVERS_FONT_H__
#define __APP_DRIVERS_FONT_H__

#ifdef __cplusplus
extern "C" {
#endif

    /* Includes ------------------------------------------------------------------*/

/* USER CODE BEGIN Includes */
#include <stdint.h>
/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */
    /* 字体相关结构定义 */
    typedef struct _pFont {
        const uint8_t* pTable; //	字模数组地址
        uint16_t width;        //	单个字符的字模宽度
        uint16_t height;       //	单个字符的字模长度
        uint16_t Sizes;        //	单个字符的字模数据个数
        uint16_t Table_Rows;   // 该参数只有汉字字模用到，表示二维数组的行大小
    } pFONT;

    /*------------------------------------ 中文字体 ---------------------------------------------*/

    extern pFONT CH_Font12; //	1212字体
    extern pFONT CH_Font16; //	1616字体
    extern pFONT CH_Font20; //	2020字体
    extern pFONT CH_Font24; //	2424字体
    extern pFONT CH_Font32; //	3232字体

    /*------------------------------------ ASCII字体 ---------------------------------------------*/

    extern pFONT ASCII_Font32; // 3216 字体
    extern pFONT ASCII_Font24; // 2412 字体
    extern pFONT ASCII_Font20; // 2010 字体
    extern pFONT ASCII_Font16; // 1608 字体
    extern pFONT ASCII_Font12; // 1206 字体

    /* USER CODE END Private defines */

    /* USER CODE BEGIN Prototypes */

    /* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __APP_DRIVERS_FONT_H__ */

