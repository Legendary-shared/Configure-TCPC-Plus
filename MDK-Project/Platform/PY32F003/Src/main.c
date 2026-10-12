/**
  ******************************************************************************
  * @file    main.c
  * @brief   PY32F003 I2C-master example for LDR6021Q TCPC+ configuration.
  *
  * After power-up, wait 10 s, request 9 V for this power cycle, then save a
  * preference for the local port to become DFP. This MCU is not a TCPM: the
  * LDR6021Q handles the Type-C/PD protocol itself.
  ******************************************************************************
  */
#include "main.h"
#include "i2c_master.h"

#define STARTUP_DELAY_MS          10000u
#define I2C_SLAVE_ADDRESS_7BIT    0x50u
#define I2C_CONFIG_OPTION         0x00u
#define I2C_SINK_TARGET_VOLTAGE   0x18u
#define I2C_DR_SWAP_POLICY        0x32u
#define I2C_OPTION_RUNTIME        0xc0u /* Access enabled; WRITE_TO_INFO=0. */
#define I2C_OPTION_INFO           0xe0u /* Access enabled; WRITE_TO_INFO=1. */
#define I2C_OPTION_DEFINED_MASK   0xe0u
#define I2C_TARGET_9V_50MV_LSB   180u   /* 9 V / 50 mV = 0x00b4. */
#define I2C_PREFER_DFP           0x01u
#define I2C_RETRY_COUNT           3u     /* Three retries after first try. */
#define I2C_RETRY_DELAY_MS        10u
#define I2C_INFO_WRITE_DELAY_MS   20u

typedef enum {
    CONFIG_WAITING = 0,
    CONFIG_SUCCESS,
    CONFIG_INIT_FAILED,
    CONFIG_OPTION_READ_FAILED,
    CONFIG_OPTION_WRITE_FAILED,
    CONFIG_OPTION_VERIFY_READ_FAILED,
    CONFIG_OPTION_VERIFY_MISMATCH,
    CONFIG_INITIAL_READ_FAILED,
    CONFIG_WRITE_FAILED,
    CONFIG_VERIFY_READ_FAILED,
    CONFIG_VERIFY_MISMATCH
} config_result_t;

/* Inspect these variables with a debugger to diagnose any failed step. */
volatile config_result_t g_config_result = CONFIG_WAITING;
volatile config_result_t g_voltage_result = CONFIG_WAITING;
volatile config_result_t g_dfp_result = CONFIG_WAITING;
volatile i2c_master_status_t g_i2c_last_status = I2C_MASTER_OK;
volatile i2c_master_status_t g_i2c_last_recovery_status = I2C_MASTER_OK;
volatile uint8_t g_voltage_attempt_count;
volatile uint8_t g_dfp_attempt_count;
volatile uint8_t g_option_value_before;
volatile uint8_t g_option_value_after;
volatile uint16_t g_voltage_before;
volatile uint16_t g_voltage_after;
volatile uint8_t g_dfp_before;
volatile uint8_t g_dfp_after;

static config_result_t select_write_target(uint8_t option)
{
    uint8_t value;

    /* The option register is also read before it is written. */
    g_i2c_last_status = i2c_master_register_read(
        I2C_SLAVE_ADDRESS_7BIT, I2C_CONFIG_OPTION,
        I2C_MASTER_REGISTER_8BIT, &value, 1u,
        I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_OPTION_READ_FAILED;
    }
    g_option_value_before = value;

    /* An unchanged option does not need another write cycle. */
    if ((value & I2C_OPTION_DEFINED_MASK) == option) {
        g_option_value_after = value;
        return CONFIG_SUCCESS;
    }

    value = option;
    g_i2c_last_status = i2c_master_register_write(
        I2C_SLAVE_ADDRESS_7BIT, I2C_CONFIG_OPTION,
        I2C_MASTER_REGISTER_8BIT, &value, 1u,
        I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_OPTION_WRITE_FAILED;
    }

    g_i2c_last_status = i2c_master_register_read(
        I2C_SLAVE_ADDRESS_7BIT, I2C_CONFIG_OPTION,
        I2C_MASTER_REGISTER_8BIT, &value, 1u,
        I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_OPTION_VERIFY_READ_FAILED;
    }
    g_option_value_after = value;
    return ((value & I2C_OPTION_DEFINED_MASK) == option)
               ? CONFIG_SUCCESS
               : CONFIG_OPTION_VERIFY_MISMATCH;
}

static config_result_t ensure_read_access(void)
{
    uint8_t value;

    g_i2c_last_status = i2c_master_register_read(
        I2C_SLAVE_ADDRESS_7BIT, I2C_CONFIG_OPTION,
        I2C_MASTER_REGISTER_8BIT, &value, 1u,
        I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_OPTION_READ_FAILED;
    }
    g_option_value_before = value;
    g_option_value_after = value;
    if ((value & 0x80u) != 0u) {
        return CONFIG_SUCCESS;
    }

    /* CONFIGURABLE must be enabled before reading parameter registers. */
    return select_write_target(I2C_OPTION_RUNTIME);
}

static config_result_t program_register_once(uint8_t address,
                                              const uint8_t *desired,
                                              uint16_t length,
                                              uint8_t option,
                                              volatile uint16_t *before,
                                              volatile uint16_t *after)
{
    uint8_t bytes[2];
    config_result_t result;

    result = ensure_read_access();
    if (result != CONFIG_SUCCESS) {
        return result;
    }

    /* Register reads and writes use one transaction for the full width. */
    g_i2c_last_status = i2c_master_register_read(
        I2C_SLAVE_ADDRESS_7BIT, address, I2C_MASTER_REGISTER_8BIT,
        bytes, length, I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_INITIAL_READ_FAILED;
    }
    *before = (uint16_t)bytes[0];
    if (length == 2u) {
        *before |= (uint16_t)((uint16_t)bytes[1] << 8u);
    }

    /* An already-matching value needs neither a target write nor an Info
       selection. Treat the initial read as the verified final value. */
    if (bytes[0] == desired[0] &&
        (length != 2u || bytes[1] == desired[1])) {
        *after = *before;
        return CONFIG_SUCCESS;
    }

    /* Select RAM/runtime or Info only when a target write is needed. */
    result = select_write_target(option);
    if (result != CONFIG_SUCCESS) {
        return result;
    }

    g_i2c_last_status = i2c_master_register_write(
        I2C_SLAVE_ADDRESS_7BIT, address, I2C_MASTER_REGISTER_8BIT,
        desired, length, I2C_MASTER_DEFAULT_TIMEOUT_MS);

    /* Even an error return can follow a completed Info write. Do not issue
       another I2C transaction until at least 20 ms have passed. */
    if (option == I2C_OPTION_INFO) {
        HAL_Delay(I2C_INFO_WRITE_DELAY_MS);
    }
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_WRITE_FAILED;
    }

    g_i2c_last_status = i2c_master_register_read(
        I2C_SLAVE_ADDRESS_7BIT, address, I2C_MASTER_REGISTER_8BIT,
        bytes, length, I2C_MASTER_DEFAULT_TIMEOUT_MS);
    if (g_i2c_last_status != I2C_MASTER_OK) {
        return CONFIG_VERIFY_READ_FAILED;
    }
    *after = (uint16_t)bytes[0];
    if (length == 2u) {
        *after |= (uint16_t)((uint16_t)bytes[1] << 8u);
    }
    if (bytes[0] != desired[0] ||
        (length == 2u && bytes[1] != desired[1])) {
        return CONFIG_VERIFY_MISMATCH;
    }
    return CONFIG_SUCCESS;
}

static config_result_t program_register_with_retry(uint8_t address,
                                                    const uint8_t *desired,
                                                    uint16_t length,
                                                    uint8_t option,
                                                    volatile uint16_t *before,
                                                    volatile uint16_t *after,
                                                    volatile uint8_t *attempts)
{
    config_result_t result = CONFIG_WAITING;
    uint8_t attempt;

    for (attempt = 0u; attempt <= I2C_RETRY_COUNT; ++attempt) {
        *attempts = (uint8_t)(attempt + 1u);
        result = program_register_once(address, desired, length,
                                       option, before, after);
        if (result == CONFIG_SUCCESS) {
            break;
        }
        if (attempt < I2C_RETRY_COUNT) {
            if (result != CONFIG_OPTION_VERIFY_MISMATCH &&
                result != CONFIG_VERIFY_MISMATCH) {
                g_i2c_last_recovery_status = i2c_master_recover_bus();
            }
            HAL_Delay(I2C_RETRY_DELAY_MS);
        }
    }
    return result;
}

int main(void)
{
    static const uint8_t target_9v[2] = {
        (uint8_t)I2C_TARGET_9V_50MV_LSB,
        (uint8_t)(I2C_TARGET_9V_50MV_LSB >> 8u)
    };
    static const uint8_t prefer_dfp[1] = { I2C_PREFER_DFP };
    volatile uint16_t voltage_before = 0u;
    volatile uint16_t voltage_after = 0u;
    volatile uint16_t dfp_before = 0u;
    volatile uint16_t dfp_after = 0u;

    HAL_Init();
    HAL_Delay(STARTUP_DELAY_MS);

    g_i2c_last_status = i2c_master_init();
    if (g_i2c_last_status != I2C_MASTER_OK) {
        g_config_result = CONFIG_INIT_FAILED;
        while (1) {
        }
    }

    /* 18H-19H: 0x00b4 = 9 V, little-endian. Runtime only; no Info write. */
    g_voltage_result = program_register_with_retry(
        I2C_SINK_TARGET_VOLTAGE, target_9v, 2u, I2C_OPTION_RUNTIME,
        &voltage_before, &voltage_after, &g_voltage_attempt_count);
    g_voltage_before = voltage_before;
    g_voltage_after = voltage_after;
    g_config_result = g_voltage_result;
    if (g_voltage_result != CONFIG_SUCCESS) {
        while (1) {
        }
    }

    /* 32H: 01H = prefer DFP; save this policy to Info. */
    g_dfp_result = program_register_with_retry(
        I2C_DR_SWAP_POLICY, prefer_dfp, 1u, I2C_OPTION_INFO,
        &dfp_before, &dfp_after, &g_dfp_attempt_count);
    g_dfp_before = (uint8_t)dfp_before;
    g_dfp_after = (uint8_t)dfp_after;
    g_config_result = g_dfp_result;

    while (1) {
    }
}
