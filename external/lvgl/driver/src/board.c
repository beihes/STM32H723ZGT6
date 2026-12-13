#include "../inc/board.h"
#include <rtthread.h>
#include <rtdevice.h>
#define DBG_LVL DBG_LOG
#define LOG_TAG "lvgl"
#include <rtdbg.h>
#include <drivers/dev_spi.h>
#include <drv_common.h>
#include <lvgl.h>

#if LV_USE_LOG
static void lv_rt_log_cb(lv_log_level_t level, const char* buf) {
    (void)level;
    rt_kprintf("[LVGL] %s", buf);
}
#endif

#define LVGL_DISPLAY_WIDTH  240
#define LVGL_DISPLAY_HEIGHT 240
#define LVGL_DRAW_BUF_LINES 20

#define LVGL_LCD_DC_PIN GET_PIN(G, 8)
#define LVGL_LCD_BL_PIN GET_PIN(G, 12)
#define LVGL_LCD_SPI_NAME "lvgl_lcd"

static struct rt_spi_device lcd_spi_device;
static struct rt_spi_configuration lcd_spi_config = {
    .mode = RT_SPI_MASTER | RT_SPI_MODE_0 | RT_SPI_MSB | RT_SPI_NO_CS,
    .data_width = 8,
    .max_hz = 20000000,
};

static uint16_t disp_buf[LVGL_DISPLAY_WIDTH * LVGL_DRAW_BUF_LINES];
static uint8_t pixel_line[LVGL_DISPLAY_WIDTH * sizeof(uint16_t)];

static rt_err_t lcd_send_command(uint8_t command) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_LOW);
    return rt_spi_send(&lcd_spi_device, &command, sizeof(command)) == sizeof(command) ?
        RT_EOK : -RT_EIO;
}

static rt_err_t lcd_send_data(const uint8_t* data, rt_size_t size) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);
    return rt_spi_send(&lcd_spi_device, data, size) == size ? RT_EOK : -RT_EIO;
}

static rt_err_t lcd_set_window(const lv_area_t* area) {
    uint8_t address[4];
    rt_err_t result;

    address[0] = (uint8_t)(area->x1 >> 8);
    address[1] = (uint8_t)area->x1;
    address[2] = (uint8_t)(area->x2 >> 8);
    address[3] = (uint8_t)area->x2;
    result = lcd_send_command(0x2A);
    if (result != RT_EOK || lcd_send_data(address, sizeof(address)) != RT_EOK) {
        return -RT_EIO;
    }

    address[0] = (uint8_t)(area->y1 >> 8);
    address[1] = (uint8_t)area->y1;
    address[2] = (uint8_t)(area->y2 >> 8);
    address[3] = (uint8_t)area->y2;
    result = lcd_send_command(0x2B);
    if (result != RT_EOK || lcd_send_data(address, sizeof(address)) != RT_EOK) {
        return -RT_EIO;
    }

    return lcd_send_command(0x2C);
}

static void disp_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    rt_err_t result = RT_EOK;
    rt_uint32_t width;
    rt_uint32_t height;

    if (area->x1 < 0 || area->y1 < 0 || area->x2 >= LVGL_DISPLAY_WIDTH || area->y2 >= LVGL_DISPLAY_HEIGHT || area->x2 < area->x1 || area->y2 < area->y1) {
        rt_kprintf("LVGL flush area is out of display bounds\n");
        lv_display_flush_ready(disp);
        return;
    }

    width = (rt_uint32_t)(area->x2 - area->x1 + 1);
    height = (rt_uint32_t)(area->y2 - area->y1 + 1);
    result = lcd_set_window(area);

    for (rt_uint32_t row = 0; result == RT_EOK && row < height; row++) {
        const uint8_t* src = px_map + row * width * sizeof(uint16_t);
        for (rt_uint32_t column = 0; column < width; column++) {
            pixel_line[column * 2] = src[column * 2 + 1];
            pixel_line[column * 2 + 1] = src[column * 2];
        }
        result = lcd_send_data(pixel_line, width * sizeof(uint16_t));
    }

    if (result != RT_EOK) {
        rt_kprintf("LVGL LCD SPI transfer failed: %d\n", result);
    }
    lv_display_flush_ready(disp);
}

static int lvgl_init(void) {
    rt_err_t result;

    lv_init();

#if LV_USE_LOG
    lv_log_register_print_cb(lv_rt_log_cb);
#endif

    result = rt_spi_bus_attach_device(&lcd_spi_device, LVGL_LCD_SPI_NAME, "spi6", RT_NULL);
    if (result != RT_EOK) {
        rt_kprintf("LVGL LCD SPI device attach failed: %d\n", result);
        return result;
    }

    result = rt_spi_configure(&lcd_spi_device, &lcd_spi_config);
    if (result != RT_EOK) {
        rt_kprintf("LVGL LCD SPI configure failed: %d\n", result);
        return result;
    }

    rt_pin_mode(LVGL_LCD_DC_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);

    lv_display_t* disp = lv_display_create(LVGL_DISPLAY_WIDTH, LVGL_DISPLAY_HEIGHT);
    if (disp == NULL) {
        rt_kprintf("LVGL display creation failed\n");
        return -RT_ENOMEM;
    }

    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, disp_buf, NULL, sizeof(disp_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, disp_flush_cb);
    LOG_D("LVGL init successed");
    rt_pin_mode(LVGL_LCD_BL_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(LVGL_LCD_BL_PIN, PIN_HIGH);
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    rt_kprintf("total=%d free=%d biggest=%d\n", mon.total_size, mon.free_size, mon.free_biggest_size);
    return RT_EOK;
}

INIT_APP_EXPORT(lvgl_init);