/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author         Notes
 * 2018-11-27     zylx           first version
 * 2026-11-06     Copilot        rewrite driver following STM32 SPI driver
 */

#include "board.h"
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_octospi.h"
#include "drv_config.h"

#ifdef RT_USING_QSPI

#define DRV_DEBUG
#define LOG_TAG              "drv.octospi"
#include "drv_log.h"

#if defined(BSP_USING_OCTOSPI1) || defined(BSP_USING_OCTOSPI2)

enum {
#ifdef BSP_USING_OCTOSPI1
    OCTOSPI1_INDEX,
#endif
#ifdef BSP_USING_OCTOSPI2
    OCTOSPI2_INDEX,
#endif
    OCTOSPI_COUNT
};

struct stm32_octospi_config {
    OCTOSPI_TypeDef* Instance;
    const char* name;
};

static struct stm32_octospi_config octospi_config[] = {
#ifdef BSP_USING_OCTOSPI1
    OCTOSPI1_BUS_CONFIG,
#endif
#ifdef BSP_USING_OCTOSPI2
    OCTOSPI2_BUS_CONFIG,
#endif
};

struct stm32_octospi {
    OSPI_HandleTypeDef handle;
    const struct stm32_octospi_config* config;
    rt_bool_t initialized;
    struct rt_spi_bus spi_bus;
};

struct stm32_octospi_device {
    struct rt_qspi_device qspi_device;
    void (*enter_mode)(void);
    void (*exit_mode)(void);
};

static struct stm32_octospi octospi_bus_obj[sizeof(octospi_config) / sizeof(octospi_config[0])];

static const uint32_t instructionLineModes[] = {
    HAL_OSPI_INSTRUCTION_NONE,
    HAL_OSPI_INSTRUCTION_1_LINE,
    HAL_OSPI_INSTRUCTION_2_LINES,
    HAL_OSPI_INSTRUCTION_4_LINES,
    HAL_OSPI_INSTRUCTION_8_LINES,
};

static const uint32_t addressLineModes[] = {
    HAL_OSPI_ADDRESS_NONE,
    HAL_OSPI_ADDRESS_1_LINE,
    HAL_OSPI_ADDRESS_2_LINES,
    HAL_OSPI_ADDRESS_4_LINES,
    HAL_OSPI_ADDRESS_8_LINES,
};

static const uint32_t alternateBytesLineModes[] = {
    HAL_OSPI_ALTERNATE_BYTES_NONE,
    HAL_OSPI_ALTERNATE_BYTES_1_LINE,
    HAL_OSPI_ALTERNATE_BYTES_2_LINES,
    HAL_OSPI_ALTERNATE_BYTES_4_LINES,
    HAL_OSPI_ALTERNATE_BYTES_8_LINES,
};

static const uint32_t data_line_modes[] = {
    HAL_OSPI_DATA_NONE,
    HAL_OSPI_DATA_1_LINE,
    HAL_OSPI_DATA_2_LINES,
    HAL_OSPI_DATA_4_LINES,
    HAL_OSPI_DATA_8_LINES,
};

static rt_err_t stm32_octospi_get_device_size(rt_uint32_t medium_size, uint32_t* device_size) {
    rt_uint32_t address_bits = 0;
    if (medium_size == 0 || (medium_size & (medium_size - 1)) != 0) {
        return -RT_EINVAL;
    }
    while (medium_size > 1) {
        medium_size >>= 1;
        address_bits++;
    }
    if (address_bits == 0 || address_bits > 32) {
        return -RT_EINVAL;
    }
    *device_size = address_bits;
    return RT_EOK;
}

static rt_err_t stm32_octospi_get_line_mode(rt_uint8_t lines, rt_uint8_t max_width, const uint32_t* line_modes, uint32_t* mode) {
    rt_size_t index;
    if (lines > max_width) { return -RT_EINVAL; }
    switch (lines) {
        case 0:index = 0;break;
        case 1:index = 1;break;
        case 2:index = 2;break;
        case 4:index = 3;break;
        case 8:index = 4;break;
        default:return -RT_EINVAL;
    }
    *mode = line_modes[index];
    return RT_EOK;
}

static rt_err_t stm32_octospi_init(struct stm32_octospi* octospi, struct rt_qspi_device* device, struct rt_spi_configuration* cfg) {
    OSPI_HandleTypeDef* handle;
    OSPIM_CfgTypeDef manager_config = { 0 };
    rt_uint32_t clock;
    rt_uint32_t divisor;
    uint32_t device_size;

    RT_ASSERT(octospi != RT_NULL);
    RT_ASSERT(device != RT_NULL);
    RT_ASSERT(cfg != RT_NULL);

    handle = &octospi->handle;
    octospi->initialized = RT_FALSE;
    if (cfg->max_hz == 0 || cfg->data_width != 8 || (device->config.qspi_dl_width != 1 && device->config.qspi_dl_width != 2 && device->config.qspi_dl_width != 4) ||
        stm32_octospi_get_device_size(device->config.medium_size, &device_size) != RT_EOK) {
        LOG_E("%s invalid QSPI config: max_hz=%u, data_width=%u, line_width=%u, medium_size=%u", octospi->config->name, cfg->max_hz, cfg->data_width, device->config.qspi_dl_width, device->config.medium_size);
        return -RT_EINVAL;
    }

    clock = HAL_RCC_GetHCLKFreq();
    if (clock == 0) {
        LOG_E("%s has no OSPI clock", octospi->config->name);
        return -RT_EIO;
    }

    divisor = clock / cfg->max_hz;
    if ((clock % cfg->max_hz) != 0) {
        divisor++;
    }
    if (divisor < 2) {
        divisor = 2;
    }
    if (divisor > 257) {
        LOG_E("%s requested frequency is below the supported range", octospi->config->name);
        return -RT_EINVAL;
    }

    handle->Instance = octospi->config->Instance;
    handle->Init.FifoThreshold = 8;
    handle->Init.DualQuad = HAL_OSPI_DUALQUAD_DISABLE;
    handle->Init.MemoryType = HAL_OSPI_MEMTYPE_MICRON;
    handle->Init.DeviceSize = device_size;
    handle->Init.ChipSelectHighTime = 1;
    handle->Init.FreeRunningClock = HAL_OSPI_FREERUNCLK_DISABLE;
    handle->Init.ClockMode = (cfg->mode & RT_SPI_CPOL) ? HAL_OSPI_CLOCK_MODE_3 : HAL_OSPI_CLOCK_MODE_0;
    handle->Init.WrapSize = HAL_OSPI_WRAP_NOT_SUPPORTED;
    handle->Init.ClockPrescaler = divisor;
    handle->Init.SampleShifting = HAL_OSPI_SAMPLE_SHIFTING_HALFCYCLE;
    handle->Init.DelayHoldQuarterCycle = HAL_OSPI_DHQC_DISABLE;
    handle->Init.ChipSelectBoundary = 0;
    handle->Init.DelayBlockBypass = HAL_OSPI_DELAY_BLOCK_BYPASSED;
    handle->Init.MaxTran = 0;
    handle->Init.Refresh = 0;

    if (HAL_OSPI_Init(handle) != HAL_OK) {
        LOG_E("%s HAL_OSPI_Init failed: %d", octospi->config->name, handle->ErrorCode);
        return -RT_EIO;
    }

    if (handle->Instance == OCTOSPI1) {
        manager_config.ClkPort = 1;
        manager_config.NCSPort = 1;
        manager_config.IOLowPort = HAL_OSPIM_IOPORT_1_LOW;
    } else {
        manager_config.ClkPort = 2;
        manager_config.NCSPort = 2;
        manager_config.IOLowPort = HAL_OSPIM_IOPORT_2_LOW;
    }
    manager_config.Req2AckTime = 1;
    if (HAL_OSPIM_Config(handle, &manager_config, HAL_OSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK) {
        LOG_E("%s HAL_OSPIM_Config failed: %d", octospi->config->name, handle->ErrorCode);
        return -RT_EIO;
    }
    octospi->initialized = RT_TRUE;
    LOG_D("%s init done, clock=%d Hz, prescaler=%d", octospi->config->name, clock, handle->Init.ClockPrescaler);
    return RT_EOK;
}

static rt_err_t stm32_octospi_prepare_command(struct rt_qspi_device* device, struct rt_qspi_message* message, OSPI_RegularCmdTypeDef* command) {
    rt_uint8_t max_width = device->config.qspi_dl_width;
    command->OperationType = HAL_OSPI_OPTYPE_COMMON_CFG;
    command->FlashId = HAL_OSPI_FLASH_ID_1;
    command->Instruction = message->instruction.content;
    command->InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    command->InstructionDtrMode = device->config.ddr_mode ? HAL_OSPI_INSTRUCTION_DTR_ENABLE : HAL_OSPI_INSTRUCTION_DTR_DISABLE;

    if (stm32_octospi_get_line_mode(message->instruction.qspi_lines, max_width, instructionLineModes, &command->InstructionMode) != RT_EOK) {
        LOG_E("Invalid instruction line count: %d", message->instruction.qspi_lines);
        return -RT_EINVAL;
    }

    if (stm32_octospi_get_line_mode(message->address.qspi_lines, max_width, addressLineModes, &command->AddressMode) != RT_EOK) {
        LOG_E("Invalid address line count: %d", message->address.qspi_lines);
        return -RT_EINVAL;
    }
    command->Address = message->address.content;
    command->AddressDtrMode = device->config.ddr_mode ? HAL_OSPI_ADDRESS_DTR_ENABLE : HAL_OSPI_ADDRESS_DTR_DISABLE;
    switch (message->address.size) {
        case 8:
            command->AddressSize = HAL_OSPI_ADDRESS_8_BITS;
            break;
        case 16:
            command->AddressSize = HAL_OSPI_ADDRESS_16_BITS;
            break;
        case 24:
            command->AddressSize = HAL_OSPI_ADDRESS_24_BITS;
            break;
        case 32:
            command->AddressSize = HAL_OSPI_ADDRESS_32_BITS;
            break;
        case 0:
            command->AddressSize = HAL_OSPI_ADDRESS_8_BITS;
            break;
        default:
            LOG_E("Invalid address size: %d", message->address.size);
            return -RT_EINVAL;
    }

    if (stm32_octospi_get_line_mode(message->alternate_bytes.qspi_lines, max_width,
        alternateBytesLineModes,
        &command->AlternateBytesMode) != RT_EOK) {
        LOG_E("Invalid alternate-byte line count: %d", message->alternate_bytes.qspi_lines);
        return -RT_EINVAL;
    }
    command->AlternateBytes = message->alternate_bytes.content;
    command->AlternateBytesDtrMode = device->config.ddr_mode ? HAL_OSPI_ALTERNATE_BYTES_DTR_ENABLE : HAL_OSPI_ALTERNATE_BYTES_DTR_DISABLE;
    switch (message->alternate_bytes.size) {
        case 0:
        case 8:
            command->AlternateBytesSize = HAL_OSPI_ALTERNATE_BYTES_8_BITS;
            break;
        case 16:
            command->AlternateBytesSize = HAL_OSPI_ALTERNATE_BYTES_16_BITS;
            break;
        case 24:
            command->AlternateBytesSize = HAL_OSPI_ALTERNATE_BYTES_24_BITS;
            break;
        case 32:
            command->AlternateBytesSize = HAL_OSPI_ALTERNATE_BYTES_32_BITS;
            break;
        default:
            LOG_E("Invalid alternate-byte size: %d", message->alternate_bytes.size);
            return -RT_EINVAL;
    }

    if (stm32_octospi_get_line_mode(message->qspi_data_lines, max_width, data_line_modes, &command->DataMode) != RT_EOK) {
        LOG_E("Invalid data line count: %d", message->qspi_data_lines);
        return -RT_EINVAL;
    }
    command->NbData = (uint32_t)message->parent.length;
    command->DataDtrMode = device->config.ddr_mode ? HAL_OSPI_DATA_DTR_ENABLE : HAL_OSPI_DATA_DTR_DISABLE;
    command->DummyCycles = message->dummy_cycles;
    command->DQSMode = HAL_OSPI_DQS_DISABLE;
    command->SIOOMode = HAL_OSPI_SIOO_INST_EVERY_CMD;

    if (message->dummy_cycles > 31 ||
        ((message->parent.length == 0) != (message->qspi_data_lines == 0))) {
        LOG_E("Invalid data length or dummy cycle count");
        return -RT_EINVAL;
    }

    return RT_EOK;
}

static void stm32_octospi_set_cs(struct rt_spi_device* device, rt_bool_t active) {
#ifdef BSP_QSPI_USING_SOFTCS
    if (device->cs_pin != PIN_NONE) {
        rt_base_t level = (device->config.mode & RT_SPI_CS_HIGH) ?
            (active ? PIN_HIGH : PIN_LOW) :
            (active ? PIN_LOW : PIN_HIGH);
        rt_pin_write(device->cs_pin, level);
    }
#else
    RT_UNUSED(device);
    RT_UNUSED(active);
#endif
}

static rt_ssize_t stm32_octospi_xfer(struct rt_spi_device* device, struct rt_spi_message* message) {
    struct stm32_octospi* octospi = RT_NULL;
    struct rt_qspi_message* qspi_message = RT_NULL;
    OSPI_RegularCmdTypeDef command = { 0 };
    HAL_StatusTypeDef status;
    rt_ssize_t result = -RT_EIO;

    RT_ASSERT(device != RT_NULL);
    RT_ASSERT(device->bus != RT_NULL);
    RT_ASSERT(message != RT_NULL);

    octospi = rt_container_of(device->bus, struct stm32_octospi, spi_bus);
    qspi_message = (struct rt_qspi_message*)message;

    if (!octospi->initialized) {
        LOG_E("%s transfer requested before successful configuration", octospi->config->name);
        return -RT_EIO;
    }

    if ((message->send_buf != RT_NULL && message->recv_buf != RT_NULL) || (message->length != 0 && message->send_buf == RT_NULL && message->recv_buf == RT_NULL)) {
        LOG_E("%s invalid transfer buffers", octospi->config->name);
        return -RT_EINVAL;
    }

    if (message->cs_take) {
        stm32_octospi_set_cs(device, RT_TRUE);
    }

    if (stm32_octospi_prepare_command((struct rt_qspi_device*)device,
        qspi_message, &command) != RT_EOK) {
        goto __exit;
    }

    status = HAL_OSPI_Command(&octospi->handle, &command, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
    if (status != HAL_OK) {
        LOG_E("%s command failed: status=%d, error=0x%08x", octospi->config->name, status, octospi->handle.ErrorCode);
        goto __exit;
    }

    if (message->length == 0) {
        result = 1;
    } else if (message->send_buf != RT_NULL) {
        status = HAL_OSPI_Transmit(&octospi->handle, (uint8_t*)message->send_buf, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
        if (status == HAL_OK) {
            result = message->length;
        } else {
            LOG_E("%s transmit failed: status=%d, error=0x%08x", octospi->config->name, status, octospi->handle.ErrorCode);
        }
    } else {
        status = HAL_OSPI_Receive(&octospi->handle, (uint8_t*)message->recv_buf, HAL_OSPI_TIMEOUT_DEFAULT_VALUE);
        if (status == HAL_OK) {
            result = message->length;
        } else {
            LOG_E("%s receive failed: status=%d, error=0x%08x", octospi->config->name, status, octospi->handle.ErrorCode);
        }
    }

__exit:
    if (message->cs_release) {
        stm32_octospi_set_cs(device, RT_FALSE);
    }

    return result;
}

static rt_err_t stm32_octospi_configure(struct rt_spi_device* device,
    struct rt_spi_configuration* configuration) {
    struct stm32_octospi* octospi;
    struct rt_qspi_device* qspi_device;

    RT_ASSERT(device != RT_NULL);
    RT_ASSERT(configuration != RT_NULL);

    octospi = rt_container_of(device->bus, struct stm32_octospi, spi_bus);
    qspi_device = (struct rt_qspi_device*)device;

    /*
     * rt_qspi_configure() populates qspi_device->config.parent, whereas the
     * SPI core passes device->config to this callback. Keep both views in sync.
     */
    *configuration = qspi_device->config.parent;
    return stm32_octospi_init(octospi, qspi_device, configuration);
}

static const struct rt_spi_ops stm32_octospi_ops = {
    .configure = stm32_octospi_configure,
    .xfer = stm32_octospi_xfer,
};

static void stm32_octospi_enter_mode(struct rt_qspi_device* device) {
    struct stm32_octospi_device* octospi_device = rt_container_of(device, struct stm32_octospi_device, qspi_device);

    if (octospi_device->enter_mode != RT_NULL) {
        octospi_device->enter_mode();
    }
}

static void stm32_octospi_exit_mode(struct rt_qspi_device* device) {
    struct stm32_octospi_device* octospi_device =
        rt_container_of(device, struct stm32_octospi_device, qspi_device);

    if (octospi_device->exit_mode != RT_NULL) {
        octospi_device->exit_mode();
    }
}

rt_err_t rt_hw_octospi_device_attach(const char* bus_name, const char* device_name, rt_base_t cs_pin, rt_uint8_t data_line_width, void (*enter_qspi_mode)(void), void (*exit_qspi_mode)(void)) {
    struct stm32_octospi_device* octospi_device;
    rt_err_t result;

    RT_ASSERT(bus_name != RT_NULL);
    RT_ASSERT(device_name != RT_NULL);
    RT_ASSERT(data_line_width == 1 || data_line_width == 2 || data_line_width == 4);

    octospi_device = rt_calloc(1, sizeof(*octospi_device));
    if (octospi_device == RT_NULL) {
        LOG_E("No memory for QSPI device %s", device_name);
        return -RT_ENOMEM;
    }

    octospi_device->enter_mode = enter_qspi_mode;
    octospi_device->exit_mode = exit_qspi_mode;
    octospi_device->qspi_device.config.qspi_dl_width = data_line_width;
    octospi_device->qspi_device.enter_qspi_mode = enter_qspi_mode != RT_NULL ? stm32_octospi_enter_mode : RT_NULL;
    octospi_device->qspi_device.exit_qspi_mode = exit_qspi_mode != RT_NULL ? stm32_octospi_exit_mode : RT_NULL;

#ifdef BSP_QSPI_USING_SOFTCS
    result = rt_spi_bus_attach_device_cspin(&octospi_device->qspi_device.parent, device_name, bus_name, cs_pin, RT_NULL);
#else
    result = rt_spi_bus_attach_device_cspin(&octospi_device->qspi_device.parent, device_name, bus_name, PIN_NONE, RT_NULL);
#endif
    if (result != RT_EOK) {
        LOG_E("%s attach to %s failed: %d", device_name, bus_name, result);
        rt_free(octospi_device);
        return result;
    }

    LOG_D("%s attached to %s", device_name, bus_name);
    return RT_EOK;
}

static int rt_hw_octospi_init(void) {
    rt_err_t result;
    rt_size_t i;

    for (i = 0; i < sizeof(octospi_config) / sizeof(octospi_config[0]); i++) {
        octospi_bus_obj[i].config = &octospi_config[i];
        octospi_bus_obj[i].spi_bus.parent.user_data = &octospi_config[i];
        octospi_bus_obj[i].handle.Instance = octospi_config[i].Instance;

        result = rt_qspi_bus_register(&octospi_bus_obj[i].spi_bus, octospi_config[i].name, &stm32_octospi_ops);
        if (result != RT_EOK) {
            LOG_E("%s bus register failed: %d", octospi_config[i].name, result);
            return result;
        }

        LOG_D("%s bus init done", octospi_config[i].name);
    }

    return RT_EOK;
}
INIT_BOARD_EXPORT(rt_hw_octospi_init);

#endif /* BSP_USING_OCTOSPI1 || BSP_USING_OCTOSPI2 */
#endif /* RT_USING_QSPI */
