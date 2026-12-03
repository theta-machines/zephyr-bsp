/*
 * Copyright 2026 Theta Machines
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Driver for the RTMC-G2-4IQ48 motion controller.
 *
 * Unless noted otherwise, functions return 0 on success or a negative errno.
 */

#ifndef ZEPHYR_INCLUDE_DRIVERS_MISC_RTMC_G2_RTMC_G2_H_
#define ZEPHYR_INCLUDE_DRIVERS_MISC_RTMC_G2_RTMC_G2_H_

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#ifdef __cplusplus
extern "C" {
#endif

/* General Registers */
#define RTMC_G2_REG_CORE_VERSION                0x00
#define RTMC_G2_REG_GENERAL_CSR                 0x01
#define RTMC_G2_REG_FAULT_CODE                  0x02
#define RTMC_G2_REG_WATCHDOG_TIMEOUT            0x03
#define RTMC_G2_REG_SETTLE_CYCLES               0x04

/* Motor Registers */
#define RTMC_G2_REG_MOTOR_CSR(m)                (0x10 + 0x20 * (m) + 0x00)
#define RTMC_G2_REG_UNIT_RATIO(m)               (0x10 + 0x20 * (m) + 0x01)
#define RTMC_G2_REG_SETPOINT(m)                 (0x10 + 0x20 * (m) + 0x02)
#define RTMC_G2_REG_POS_LIMIT_MIN(m)            (0x10 + 0x20 * (m) + 0x03)
#define RTMC_G2_REG_POS_LIMIT_MAX(m)            (0x10 + 0x20 * (m) + 0x04)
#define RTMC_G2_REG_VEL_LIMIT(m)                (0x10 + 0x20 * (m) + 0x05)
#define RTMC_G2_REG_ACCEL_LIMIT(m)              (0x10 + 0x20 * (m) + 0x06)
#define RTMC_G2_REG_ENC_RATIO(m)                (0x10 + 0x20 * (m) + 0x07)
#define RTMC_G2_REG_MEASURED_POS(m)             (0x10 + 0x20 * (m) + 0x08)
#define RTMC_G2_REG_MEASURED_VEL(m)             (0x10 + 0x20 * (m) + 0x09)
#define RTMC_G2_REG_FOLLOWING_ERROR_LIMIT(m)    (0x10 + 0x20 * (m) + 0x0A)
#define RTMC_G2_REG_PWM_FREQ(m)                 (0x10 + 0x20 * (m) + 0x0B)
#define RTMC_G2_REG_K_P(m)                      (0x10 + 0x20 * (m) + 0x0C)
#define RTMC_G2_REG_K_I(m)                      (0x10 + 0x20 * (m) + 0x0D)
#define RTMC_G2_REG_K_VFB(m)                    (0x10 + 0x20 * (m) + 0x0E)
#define RTMC_G2_REG_K_VFF(m)                    (0x10 + 0x20 * (m) + 0x0F)
#define RTMC_G2_REG_K_AFF(m)                    (0x10 + 0x20 * (m) + 0x10)
#define RTMC_G2_REG_SAT_MIN(m)                  (0x10 + 0x20 * (m) + 0x11)
#define RTMC_G2_REG_SAT_MAX(m)                  (0x10 + 0x20 * (m) + 0x12)
#define RTMC_G2_REG_LPF_CUTOFF(m)               (0x10 + 0x20 * (m) + 0x13)
#define RTMC_G2_REG_NOTCH_CENTER(m)             (0x10 + 0x20 * (m) + 0x14)
#define RTMC_G2_REG_NOTCH_BANDWIDTH(m)          (0x10 + 0x20 * (m) + 0x15)
#define RTMC_G2_REG_TOLERANCE(m)                (0x10 + 0x20 * (m) + 0x16)
#define RTMC_G2_REG_HOME_VELOCITY(m)            (0x10 + 0x20 * (m) + 0x17)
#define RTMC_G2_REG_DIR_DELAY(m)                (0x10 + 0x20 * (m) + 0x18)

enum rtmc_g2_motor {
    RTMC_G2_M1 = 0,
    RTMC_G2_M2 = 1,
    RTMC_G2_M3 = 2,
    RTMC_G2_M4 = 3,
    RTMC_G2_NUM_MOTORS = 4
};



/* CORE_VERSION Fields */
#define RTMC_G2_CORE_VERSION_MINOR              GENMASK(15, 0)
#define RTMC_G2_CORE_VERSION_MAJOR              GENMASK(31, 16)

/* GENERAL_CSR Fields */
#define RTMC_G2_GENERAL_CSR_UPDATE_MODE         GENMASK(1, 0)
#define RTMC_G2_GENERAL_CSR_DONE                BIT(2)
#define RTMC_G2_GENERAL_CSR_CLK_BACKUP          BIT(3)

/** Values for GENERAL_CSR's update mode field. */
enum rtmc_g2_update_mode {
    RTMC_G2_UPDATE_MODE_DISABLED = 0,
    RTMC_G2_UPDATE_MODE_INTERNAL = 1,
    RTMC_G2_UPDATE_MODE_INPUT = 2,
    RTMC_G2_UPDATE_MODE_OUTPUT = 3
};

/* FAULT_CODE Fields */
#define RTMC_G2_FAULT_CODE_NEN                  BIT(0)
#define RTMC_G2_FAULT_CODE_HARD_LIMIT           BIT(1)
#define RTMC_G2_FAULT_CODE_SOFT_LIMIT           BIT(2)
#define RTMC_G2_FAULT_CODE_WATCHDOG             BIT(3)
#define RTMC_G2_FAULT_CODE_EXTERNAL             BIT(4)
#define RTMC_G2_FAULT_CODE_FOLLOWING_ERROR      BIT(5)
#define RTMC_G2_FAULT_CODE_STEP_RATE            BIT(6)

/* Mx_CSR Fields */
#define RTMC_G2_MOTOR_CSR_PWM                   BIT(0)
#define RTMC_G2_MOTOR_CSR_VEL_MODE              BIT(1)
#define RTMC_G2_MOTOR_CSR_FEEDBACK              BIT(2)
#define RTMC_G2_MOTOR_CSR_LS_INVERT             BIT(3)
#define RTMC_G2_MOTOR_CSR_LS_IGNORE             BIT(4)
#define RTMC_G2_MOTOR_CSR_HOME                  BIT(5)
#define RTMC_G2_MOTOR_CSR_SOFT_MIN_EN           BIT(6)
#define RTMC_G2_MOTOR_CSR_SOFT_MAX_EN           BIT(7)
#define RTMC_G2_MOTOR_CSR_LS_ACTIVE             BIT(8)



/**
 * @name Register Access
 *
 * Each call is one SPI frame. These frames do not kick the watchdog.
 *
 * Returns -EINVAL if the function does not match the register's datatype
 * (uint32_t or float).
 * @{
 */
int rtmc_g2_read_u32(const struct device *dev, uint8_t reg, uint32_t *data);
int rtmc_g2_write_u32(const struct device *dev, uint8_t reg, uint32_t data);

int rtmc_g2_read_float(const struct device *dev, uint8_t reg, float *data);
int rtmc_g2_write_float(const struct device *dev, uint8_t reg, float data);
/** @} */

int rtmc_g2_kick(const struct device *dev);



/**
 * @brief Wait for the DONE pin to go HIGH. Returns immediately if DONE is
 * already HIGH.
 *
 * @retval 0 DONE is HIGH.
 * @retval -EAGAIN DONE did not go HIGH within @p timeout.
 */
int rtmc_g2_wait_done(const struct device *dev, k_timeout_t timeout);

/**
 * @brief Wait for the next rising edge of the UPDATE pin. Only useful if an
 * RTMC Core drives the UPDATE line.
 *
 * @retval 0 A rising edge occurred.
 * @retval -EAGAIN No rising edge within @p timeout.
 */
int rtmc_g2_wait_update(const struct device *dev, k_timeout_t timeout);

/**
 * @brief Fault callback, called from an ISR on the falling edge of the FAULT
 * line. Must not call blocking rtmc_g2_* functions within the callback.
 */
typedef void (*rtmc_g2_fault_cb_t)(const struct device *dev, void *user_data);

/**
 * @brief Bind the fault callback. Pass NULL to unbind.
 */
int rtmc_g2_bind_fault_callback(const struct device *dev, rtmc_g2_fault_cb_t cb, void *user_data);



/**
 * @brief Drive the RESET pin.
 */
int rtmc_g2_set_reset(const struct device *dev, bool asserted);

/**
 * @brief Drive the FAULT_IN pin. Asserting it raises EXTERNAL_FAULT.
 */
int rtmc_g2_set_fault_in(const struct device *dev, bool asserted);

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_DRIVERS_MISC_RTMC_G2_RTMC_G2_H_ */
