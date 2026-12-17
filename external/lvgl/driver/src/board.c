#include "../inc/board.h"
#include <rtthread.h>
#include <rtdevice.h>
#define DBG_LVL DBG_LOG
#define LOG_TAG "lvgl"
#include <rtdbg.h>
#include <drivers/dev_spi.h>
#include <drv_common.h>
#include <ipc/completion.h>
#include <string.h>
#include <lvgl.h>

typedef void (*lcd_spi_done_cb)(void* user_data, rt_err_t result);
extern rt_err_t rt_stm32_spi_transfer_async(struct rt_spi_device* device, const void* send_buf, rt_size_t length, lcd_spi_done_cb cb, void* user_data);

#if LV_USE_LOG
static void lv_rt_log_cb(lv_log_level_t level, const char* buf) {
    (void)level;
    rt_kprintf("[LVGL] %s", buf);
}
#endif

#define LVGL_DISPLAY_WIDTH  240
#define LVGL_DISPLAY_HEIGHT 240
#define LVGL_DRAW_BUF_LINES 60
#define LVGL_DMA_STAGE_LINES 30

#define LVGL_LCD_DC_PIN GET_PIN(G, 15)
#define LVGL_LCD_BL_PIN GET_PIN(G, 12)
#define LVGL_LCD_SPI_NAME "lvgl_lcd"

static struct rt_spi_device lcd_spi_device;
static struct rt_spi_configuration lcd_spi_config = {
    .mode = RT_SPI_MASTER | RT_SPI_MODE_0 | RT_SPI_MSB | RT_SPI_NO_CS | RT_SPI_3WIRE,
    .data_width = 8,
    .max_hz = 68750000,
};

static uint16_t disp_buf[LVGL_DISPLAY_WIDTH * LVGL_DRAW_BUF_LINES] __attribute__((aligned(32)));
static uint16_t dma_stage_buf[LVGL_DISPLAY_WIDTH * LVGL_DMA_STAGE_LINES] __attribute__((section(".RAM_D3"), aligned(32)));
static const lv_area_t full_screen_area = { 0, 0, LVGL_DISPLAY_WIDTH - 1, LVGL_DISPLAY_HEIGHT - 1 };
static struct rt_completion lcd_dma_cplt;
static volatile rt_err_t lcd_dma_result;

static const struct { uint8_t cmd; uint8_t len; uint8_t data[14]; } lcd_init_cmds[] = {
    { 0x36, 1,{ 0x00 } },
    { 0x3A, 1,{ 0x05 } },
    { 0xB2, 5,{ 0x0C, 0x0C, 0x00, 0x33, 0x33 } },
    { 0xB7, 1,{ 0x35 } },
    { 0xBB, 1,{ 0x19 } },
    { 0xC0, 1,{ 0x2C } },
    { 0xC2, 1,{ 0x01 } },
    { 0xC3, 1,{ 0x12 } },
    { 0xC4, 1,{ 0x20 } },
    { 0xC6, 1,{ 0x0F } },
    { 0xD0, 2,{ 0xA4, 0xA1 } },
    { 0xE0, 14,{ 0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23 } },
    { 0xE1, 14,{ 0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23 } },
    { 0x21, 0,{ 0 } },
    { 0x11, 0,{ 0 } },
    { 0x29, 0,{ 0 } },
    { 0x36, 1,{ 0x00 } },
};

static rt_err_t lcd_send_command(uint8_t command) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_LOW);
    return rt_spi_send(&lcd_spi_device, &command, sizeof(command)) == sizeof(command) ? RT_EOK : -RT_EIO;
}

static rt_err_t lcd_send_data(const uint8_t* data, rt_size_t size) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);
    return rt_spi_send(&lcd_spi_device, data, size) == size ? RT_EOK : -RT_EIO;
}

static rt_err_t lcd_send_pixels(const uint8_t* data, rt_size_t bytes) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);
    return rt_spi_send(&lcd_spi_device, data, bytes) == bytes ? RT_EOK : -RT_EIO;
}

static void lcd_dma_done_cb(void* user_data, rt_err_t result) {
    (void)user_data;
    lcd_dma_result = result;
    rt_completion_done(&lcd_dma_cplt);
}

static rt_err_t lcd_send_pixels_dma(const uint8_t* data, rt_size_t bytes) {
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);
    rt_completion_init(&lcd_dma_cplt);
    lcd_dma_result = -RT_EIO;
    rt_err_t err = rt_stm32_spi_transfer_async(&lcd_spi_device, data, bytes, lcd_dma_done_cb, RT_NULL);
    if (err != RT_EOK) return err;
    if (rt_completion_wait(&lcd_dma_cplt, rt_tick_from_millisecond(1000)) != RT_EOK) return -RT_ETIMEOUT;
    return lcd_dma_result;
}

static rt_err_t lcd_set_window(const lv_area_t* area) {
    uint8_t address[4];

    address[0] = (uint8_t)(area->x1 >> 8);
    address[1] = (uint8_t)area->x1;
    address[2] = (uint8_t)(area->x2 >> 8);
    address[3] = (uint8_t)area->x2;
    if (lcd_send_command(0x2A) != RT_EOK || lcd_send_data(address, sizeof(address)) != RT_EOK) return -RT_EIO;

    address[0] = (uint8_t)(area->y1 >> 8);
    address[1] = (uint8_t)area->y1;
    address[2] = (uint8_t)(area->y2 >> 8);
    address[3] = (uint8_t)area->y2;
    if (lcd_send_command(0x2B) != RT_EOK || lcd_send_data(address, sizeof(address)) != RT_EOK) return -RT_EIO;

    return lcd_send_command(0x2C);
}

static uint32_t lvgl_tick_get_cb(void) { return rt_tick_get_millisecond(); }
static void lvgl_delay_cb(uint32_t ms) { rt_thread_mdelay((rt_int32_t)ms); }

static rt_err_t lcd_controller_init(void) {
    rt_thread_mdelay(10);
    for (size_t i = 0; i < sizeof(lcd_init_cmds) / sizeof(lcd_init_cmds[0]); i++) {
        if (lcd_send_command(lcd_init_cmds[i].cmd) != RT_EOK) return -RT_EIO;
        if (lcd_init_cmds[i].len > 0 && lcd_send_data(lcd_init_cmds[i].data, lcd_init_cmds[i].len) != RT_EOK) return -RT_EIO;
        if (lcd_init_cmds[i].cmd == 0x11) rt_thread_mdelay(120);
    }
    if (lcd_set_window(&full_screen_area) != RT_EOK) return -RT_EIO;
    memset(dma_stage_buf, 0, sizeof(dma_stage_buf));
    for (size_t i = 0; i < LVGL_DISPLAY_HEIGHT / LVGL_DMA_STAGE_LINES; i++) {
        rt_err_t err = lcd_send_pixels_dma((const uint8_t*)dma_stage_buf, sizeof(dma_stage_buf));
        if (err != RT_EOK) err = lcd_send_pixels((const uint8_t*)dma_stage_buf, sizeof(dma_stage_buf));
        if (err != RT_EOK) return -RT_EIO;
    }
    return RT_EOK;
}

static void disp_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
    if (area->x1 < 0 || area->y1 < 0 || area->x2 >= LVGL_DISPLAY_WIDTH || area->y2 >= LVGL_DISPLAY_HEIGHT || area->x2 < area->x1 || area->y2 < area->y1) {
        rt_kprintf("LVGL flush area is out of display bounds\n");
        lv_display_flush_ready(disp);
        return;
    }
    if (lcd_set_window(area) != RT_EOK) {
        rt_kprintf("LVGL LCD set window failed\n");
        lv_display_flush_ready(disp);
        return;
    }

    uint32_t width = (uint32_t)(area->x2 - area->x1 + 1);
    uint32_t lines = (uint32_t)(area->y2 - area->y1 + 1);
    rt_size_t line_bytes = (rt_size_t)width * sizeof(uint16_t);
    uint32_t max_lines = (uint32_t)(sizeof(dma_stage_buf) / line_bytes);
    if (max_lines == 0) {
        rt_kprintf("LVGL LCD line too wide for DMA stage buffer\n");
        lv_display_flush_ready(disp);
        return;
    }

    const uint8_t* src = px_map;
    while (lines > 0) {
        uint32_t chunk_lines = lines > max_lines ? max_lines : lines;
        rt_size_t chunk_bytes = (rt_size_t)chunk_lines * line_bytes;
        memcpy(dma_stage_buf, src, chunk_bytes);
        rt_err_t err = lcd_send_pixels_dma((const uint8_t*)dma_stage_buf, chunk_bytes);
        if (err != RT_EOK) {
            err = lcd_send_pixels((const uint8_t*)dma_stage_buf, chunk_bytes);
        }
        if (err != RT_EOK) {
            rt_kprintf("LVGL LCD SPI transfer failed: %d\n", err);
            break;
        }
        src += chunk_bytes;
        lines -= chunk_lines;
    }
    lv_display_flush_ready(disp);
}

static int lvgl_init(void) {
    lv_init();
    lv_tick_set_cb(lvgl_tick_get_cb);
    lv_delay_set_cb(lvgl_delay_cb);

#if LV_USE_LOG
    lv_log_register_print_cb(lv_rt_log_cb);
#endif

    rt_err_t result = rt_spi_bus_attach_device(&lcd_spi_device, LVGL_LCD_SPI_NAME, "spi6", RT_NULL);
    if (result != RT_EOK) { rt_kprintf("LVGL LCD SPI device attach failed: %d\n", result); return result; }
    result = rt_spi_configure(&lcd_spi_device, &lcd_spi_config);
    if (result != RT_EOK) { rt_kprintf("LVGL LCD SPI configure failed: %d\n", result); return result; }

    rt_pin_mode(LVGL_LCD_DC_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(LVGL_LCD_DC_PIN, PIN_HIGH);
    rt_pin_mode(LVGL_LCD_BL_PIN, PIN_MODE_OUTPUT);
    rt_pin_write(LVGL_LCD_BL_PIN, PIN_LOW);

    result = lcd_controller_init();
    if (result != RT_EOK) { rt_kprintf("LVGL LCD init failed: %d\n", result); return result; }

    lv_display_t* disp = lv_display_create(LVGL_DISPLAY_WIDTH, LVGL_DISPLAY_HEIGHT);
    if (disp == NULL) { rt_kprintf("LVGL display creation failed\n"); return -RT_ENOMEM; }

    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565_SWAPPED);
    lv_display_set_buffers(disp, disp_buf, NULL, sizeof(disp_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, disp_flush_cb);
    LOG_D("LVGL init successed");
    rt_pin_write(LVGL_LCD_BL_PIN, PIN_HIGH);
    return RT_EOK;
}

INIT_APP_EXPORT(lvgl_init);