#ifndef LV_ATTR_CUSTOM_H
#define LV_ATTR_CUSTOM_H

/* 将 LVGL 的大内存数组（内存池）放到 RAM_D1 段 */
#define LV_ATTRIBUTE_LARGE_RAM_ARRAY __attribute__((section(".RAM_D1")))

#endif