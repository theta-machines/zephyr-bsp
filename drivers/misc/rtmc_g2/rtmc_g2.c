/*
 * Copyright 2026 Theta Machines
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT thetamachines_rtmc_g2

#include <errno.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/misc/rtmc_g2/rtmc_g2.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/byteorder.h>

#define OP_WRITE    BIT(0)
#define OP_KICK     BIT(1)

struct rtmc_g2_config {
    struct spi_dt_spec spi;
    struct gpio_dt_spec reset;
    struct gpio_dt_spec fault_in;
    struct gpio_dt_spec done;
    struct gpio_dt_spec update;
    struct gpio_dt_spec fault_out;
};

struct rtmc_g2_data {
    const struct device *dev;
    struct gpio_callback done_cb;
    struct gpio_callback update_cb;
    struct gpio_callback fault_cb;
    struct k_sem done_sem;
    struct k_sem update_sem;
    struct k_spinlock lock;
    rtmc_g2_fault_cb_t fault_handler;
    void *user_data;
};

// Determine if register should be accessed with `rtmc_g2_write_float()`
static bool is_float_reg(uint8_t reg) {
    // No General Registers are of type float.
    // All Motor Registers are of type float except for offsets
    // 0x00 (MOTOR_CSR) and 0x18 (DIR_DELAY).
    uint8_t offset = (reg - 0x10) & 0x1F;
    return (reg >= 0x10) && (offset != 0x00) && (offset != 0x18);
}

// Transceive over the RTMC Core's SPI bus
static int transceive(const struct device *dev, uint8_t reg, uint8_t ops, uint32_t tx, uint32_t *rx) {
    const struct rtmc_g2_config *cfg = dev->config;
    uint8_t tx_buf[6] = { reg, ops };
    uint8_t rx_buf[6];
    const struct spi_buf tx_spi_buf = { .buf = tx_buf, .len = sizeof(tx_buf) };
    const struct spi_buf rx_spi_buf = { .buf = rx_buf, .len = sizeof(rx_buf) };
    const struct spi_buf_set tx_set = { .buffers = &tx_spi_buf, .count = 1 };
    const struct spi_buf_set rx_set = { .buffers = &rx_spi_buf, .count = 1 };

    sys_put_be32(tx, &tx_buf[2]);

    int ret = spi_transceive_dt(&cfg->spi, &tx_set, &rx_set);
    if(ret == 0 && rx != NULL) {
        *rx = sys_get_be32(&rx_buf[2]);
    }

    return ret;
}

int rtmc_g2_read_u32(const struct device *dev, uint8_t reg, uint32_t *data) {
    if(is_float_reg(reg)) {
        return -EINVAL;
    }

    return transceive(dev, reg, 0, 0, data);
}

int rtmc_g2_write_u32(const struct device *dev, uint8_t reg, uint32_t data) {
    if(is_float_reg(reg)) {
        return -EINVAL;
    }

    return transceive(dev, reg, OP_WRITE, data, NULL);
}

int rtmc_g2_read_float(const struct device *dev, uint8_t reg, float *data) {
    uint32_t raw;
    int ret;

    if(!is_float_reg(reg)) {
        return -EINVAL;
    }

    ret = transceive(dev, reg, 0, 0, &raw);
    if(ret == 0) {
        memcpy(data, &raw, sizeof(raw));
    }
    return ret;
}

int rtmc_g2_write_float(const struct device *dev, uint8_t reg, float data) {
    uint32_t raw;

    if(!is_float_reg(reg)) {
        return -EINVAL;
    }

    memcpy(&raw, &data, sizeof(raw));
    return transceive(dev, reg, OP_WRITE, raw, NULL);
}

int rtmc_g2_kick(const struct device *dev) {
    return transceive(dev, RTMC_G2_REG_CORE_VERSION, OP_KICK, 0, NULL);
}

int rtmc_g2_wait_done(const struct device *dev, k_timeout_t timeout) {
    const struct rtmc_g2_config *cfg = dev->config;
    struct rtmc_g2_data *data = dev->data;
    int ret;

    if(cfg->done.port == NULL) {
        return -ENOTSUP;
    }

    // Reset before reading the pin so an edge in between is not lost
    k_sem_reset(&data->done_sem);

    ret = gpio_pin_get_dt(&cfg->done);
    if(ret != 0) {
        return ret < 0 ? ret : 0;
    }

    return k_sem_take(&data->done_sem, timeout) == 0 ? 0 : -EAGAIN;
}

int rtmc_g2_wait_update(const struct device *dev, k_timeout_t timeout) {
    const struct rtmc_g2_config *cfg = dev->config;
    struct rtmc_g2_data *data = dev->data;

    if(cfg->update.port == NULL) {
        return -ENOTSUP;
    }

    k_sem_reset(&data->update_sem);
    return k_sem_take(&data->update_sem, timeout) == 0 ? 0 : -EAGAIN;
}

int rtmc_g2_bind_fault_callback(const struct device *dev, rtmc_g2_fault_cb_t cb, void *user_data) {
    const struct rtmc_g2_config *cfg = dev->config;
    struct rtmc_g2_data *data = dev->data;

    if(cfg->fault_out.port == NULL) {
        return -ENOTSUP;
    }

    K_SPINLOCK(&data->lock) {
        data->fault_handler = cb;
        data->user_data = user_data;
    }
    return 0;
}

int rtmc_g2_set_reset(const struct device *dev, bool asserted) {
    const struct rtmc_g2_config *cfg = dev->config;

    if(cfg->reset.port == NULL) {
        return -ENOTSUP;
    }

    return gpio_pin_set_dt(&cfg->reset, asserted);
}

int rtmc_g2_set_fault_in(const struct device *dev, bool asserted) {
    const struct rtmc_g2_config *cfg = dev->config;

    if(cfg->fault_in.port == NULL) {
        return -ENOTSUP;
    }

    return gpio_pin_set_dt(&cfg->fault_in, asserted);
}



static void done_isr(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
    struct rtmc_g2_data *data = CONTAINER_OF(cb, struct rtmc_g2_data, done_cb);
    k_sem_give(&data->done_sem);
}

static void update_isr(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
    struct rtmc_g2_data *data = CONTAINER_OF(cb, struct rtmc_g2_data, update_cb);
    k_sem_give(&data->update_sem);
}

static void fault_isr(const struct device *port, struct gpio_callback *cb, uint32_t pins) {
    struct rtmc_g2_data *data = CONTAINER_OF(cb, struct rtmc_g2_data, fault_cb);
    rtmc_g2_fault_cb_t handler = NULL;
    void *user_data = NULL;

    K_SPINLOCK(&data->lock) {
        handler = data->fault_handler;
        user_data = data->user_data;
    }

    if(handler != NULL) {
        handler(data->dev, user_data);
    }
}

static int init_output(const struct gpio_dt_spec *spec) {
    if(spec->port == NULL) {
        return 0;
    }

    if(!gpio_is_ready_dt(spec)) {
        return -ENODEV;
    }

    return gpio_pin_configure_dt(spec, GPIO_OUTPUT_INACTIVE);
}

static int init_input(const struct gpio_dt_spec *spec, struct gpio_callback *cb, gpio_callback_handler_t handler) {
    int ret;

    if(spec->port == NULL) {
        return 0;
    }

    if(!gpio_is_ready_dt(spec)) {
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(spec, GPIO_INPUT);
    if(ret < 0) {
        return ret;
    }

    gpio_init_callback(cb, handler, BIT(spec->pin));

    ret = gpio_add_callback_dt(spec, cb);
    if(ret < 0) {
        return ret;
    }

    return gpio_pin_interrupt_configure_dt(spec, GPIO_INT_EDGE_TO_ACTIVE);
}

static int rtmc_g2_init(const struct device *dev) {
    const struct rtmc_g2_config *cfg = dev->config;
    struct rtmc_g2_data *data = dev->data;
    int ret;

    data->dev = dev;
    k_sem_init(&data->done_sem, 0, 1);
    k_sem_init(&data->update_sem, 0, 1);

    if(!spi_is_ready_dt(&cfg->spi)) {
        return -ENODEV;
    }

    ret = init_output(&cfg->reset);
    if(ret < 0) {
        return ret;
    }

    ret = init_output(&cfg->fault_in);
    if(ret < 0) {
        return ret;
    }

    ret = init_input(&cfg->done, &data->done_cb, done_isr);
    if(ret < 0) {
        return ret;
    }

    ret = init_input(&cfg->update, &data->update_cb, update_isr);
    if(ret < 0) {
        return ret;
    }

    return init_input(&cfg->fault_out, &data->fault_cb, fault_isr);
}

#define RTMC_G2_DEFINE(inst)                                                            \
    static struct rtmc_g2_data rtmc_g2_data_##inst;                                     \
                                                                                        \
    static const struct rtmc_g2_config rtmc_g2_config_##inst = {                        \
        .spi = SPI_DT_SPEC_INST_GET(inst, SPI_OP_MODE_MASTER | SPI_WORD_SET(8)),        \
        .reset = GPIO_DT_SPEC_INST_GET_OR(inst, reset_gpios, {0}),                      \
        .fault_in = GPIO_DT_SPEC_INST_GET_OR(inst, fault_in_gpios, {0}),                \
        .done = GPIO_DT_SPEC_INST_GET_OR(inst, done_gpios, {0}),                        \
        .update = GPIO_DT_SPEC_INST_GET_OR(inst, update_gpios, {0}),                    \
        .fault_out = GPIO_DT_SPEC_INST_GET_OR(inst, fault_out_gpios, {0}),              \
    };                                                                                  \
                                                                                        \
    DEVICE_DT_INST_DEFINE(inst, rtmc_g2_init, NULL, &rtmc_g2_data_##inst,               \
                          &rtmc_g2_config_##inst, POST_KERNEL,                          \
                          CONFIG_APPLICATION_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(RTMC_G2_DEFINE)
