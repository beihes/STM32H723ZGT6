#include "../inc/w25qxx/w25qxx.h"
#include "octospi.h"
#include "drv_octospi.h"
#include <drivers/dev_pin.h>
#include <drivers/dev_spi.h>
#include <dev_spi_flash_sfud.h>
#include <dfs_fs.h>
#include <rtthread.h>
#include <rtdbg.h>

struct rt_spi_configuration spiConfiguration = {
    .data_width = 8,
    .mode = RT_SPI_MASTER | RT_SPI_MODE_3 | RT_SPI_MSB | RT_SPI_CPOL,
    .max_hz = 1375 * 100 * 1000,
};

struct rt_qspi_configuration octospiConfiguration = {
    .qspi_dl_width = 4,
    .medium_size = 8 * 1024 * 1024,
};

static int rt_hw_w25q64_init(void) {
    octospiConfiguration.parent = spiConfiguration;
    rt_err_t ret = rt_hw_octospi_device_attach("octospi1", "OCTOSPI1", PIN_NONE, 4, MX_OCTOSPI1_Init, RT_NULL);
    if (ret != RT_EOK) {
        LOG_E("W25Q64 attach failed: %d", ret);
        return ret;
    }
    if (rt_sfud_flash_probe_ex("W25Q64", "OCTOSPI1", &spiConfiguration, &octospiConfiguration) == RT_NULL) {
        LOG_E("W25Q64 connot INIT");
        return -RT_ERROR;
    }
    // rt_qspi_flash_probe("W25Q64", "otcospi0");
    return RT_EOK;
}
INIT_COMPONENT_EXPORT(rt_hw_w25q64_init);

static int W25XXX_FileSystem_Init(void) {
    if (dfs_mount("W25Q64", "/", "elm", 0, 0) != RT_EOK) {
        LOG_E("W25Q32 FileSystem connot INIT!");
        return -RT_ERROR;
    }
    return RT_EOK;
}

INIT_APP_EXPORT(W25XXX_FileSystem_Init);