#include "main.h"
#include "i2c_master.h"
#include "i2c_master_board.h"
#include <stdbool.h>

#define I2C_MASTER_RECOVERY_CLOCK_COUNT       9u
#define I2C_MASTER_RECOVERY_STEP_DELAY_MS     1u
#define I2C_MASTER_RECOVERY_SCL_TIMEOUT_MS   25u

static I2C_HandleTypeDef g_i2c;

static bool i2c_master_wait_line_high(uint16_t pin, uint32_t timeout_ms)
{
    uint32_t tick_start = HAL_GetTick();

    while (HAL_GPIO_ReadPin(I2C_MASTER_GPIO, pin) == GPIO_PIN_RESET) {
        if ((HAL_GetTick() - tick_start) >= timeout_ms) {
            return false;
        }
    }
    return true;
}

static bool i2c_master_release_scl(void)
{
    HAL_GPIO_WritePin(I2C_MASTER_GPIO,
                      I2C_MASTER_SCL_PIN,
                      GPIO_PIN_SET);
    return i2c_master_wait_line_high(I2C_MASTER_SCL_PIN,
                                     I2C_MASTER_RECOVERY_SCL_TIMEOUT_MS);
}

static bool i2c_master_arguments_valid(uint8_t address_7bit,
                                       const void *data,
                                       uint16_t length)
{
    return (address_7bit <= 0x7fu) && (data != NULL) && (length != 0u);
}

static uint16_t i2c_master_hal_address(uint8_t address_7bit)
{
    return (uint16_t)((uint16_t)address_7bit << 1u);
}

static i2c_master_status_t i2c_master_status_from_hal(
    HAL_StatusTypeDef hal_status)
{
    uint32_t error;

    if (hal_status == HAL_OK) {
        return I2C_MASTER_OK;
    }
    if (hal_status == HAL_BUSY) {
        return I2C_MASTER_BUSY;
    }
    if (hal_status == HAL_TIMEOUT) {
        return I2C_MASTER_TIMEOUT;
    }

    error = HAL_I2C_GetError(&g_i2c);
    if ((error & HAL_I2C_ERROR_AF) != 0u) {
        return I2C_MASTER_NACK;
    }
    if ((error & HAL_I2C_ERROR_ARLO) != 0u) {
        return I2C_MASTER_ARBITRATION_LOST;
    }
    if ((error & HAL_I2C_ERROR_TIMEOUT) != 0u) {
        return I2C_MASTER_TIMEOUT;
    }
    return I2C_MASTER_BUS_ERROR;
}

static uint16_t i2c_master_hal_register_width(
    i2c_master_register_width_t register_width)
{
    return (register_width == I2C_MASTER_REGISTER_16BIT)
               ? I2C_MEMADD_SIZE_16BIT
               : I2C_MEMADD_SIZE_8BIT;
}

i2c_master_status_t i2c_master_init(void)
{
    g_i2c.Instance = I2C;
    g_i2c.Init.ClockSpeed = I2C_MASTER_BUS_SPEED_HZ;
    g_i2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
    g_i2c.Init.OwnAddress1 = 0u;
    g_i2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    g_i2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    return i2c_master_status_from_hal(HAL_I2C_Init(&g_i2c));
}

i2c_master_status_t i2c_master_recover_bus(void)
{
    GPIO_InitTypeDef gpio = {0};
    uint8_t clock_count;
    bool recovered = true;

    /* Resetting/deinitializing the peripheral first releases any SCL/SDA level
       that was left driven by an aborted hardware transaction. */
    if (HAL_I2C_DeInit(&g_i2c) != HAL_OK) {
        return I2C_MASTER_BUS_ERROR;
    }

    I2C_MASTER_GPIO_CLK_EN();
    HAL_GPIO_WritePin(I2C_MASTER_GPIO,
                      I2C_MASTER_PINS,
                      GPIO_PIN_SET);
    gpio.Pin = I2C_MASTER_PINS;
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(I2C_MASTER_GPIO, &gpio);

    /* A target may still be waiting for clocks after an interrupted byte.
       Supply at most nine clocks, as required for generic I2C bus clear. */
    if (!i2c_master_release_scl()) {
        recovered = false;
    } else if (HAL_GPIO_ReadPin(I2C_MASTER_GPIO,
                               I2C_MASTER_SDA_PIN) == GPIO_PIN_RESET) {
        for (clock_count = 0u;
             clock_count < I2C_MASTER_RECOVERY_CLOCK_COUNT;
             ++clock_count) {
            HAL_GPIO_WritePin(I2C_MASTER_GPIO,
                              I2C_MASTER_SCL_PIN,
                              GPIO_PIN_RESET);
            HAL_Delay(I2C_MASTER_RECOVERY_STEP_DELAY_MS);
            if (!i2c_master_release_scl()) {
                recovered = false;
                break;
            }
            HAL_Delay(I2C_MASTER_RECOVERY_STEP_DELAY_MS);
            if (HAL_GPIO_ReadPin(I2C_MASTER_GPIO,
                                 I2C_MASTER_SDA_PIN) == GPIO_PIN_SET) {
                break;
            }
        }
    }

    /* Generate a STOP explicitly: SDA low -> SCL high -> SDA high. */
    if (recovered) {
        HAL_GPIO_WritePin(I2C_MASTER_GPIO,
                          I2C_MASTER_SCL_PIN | I2C_MASTER_SDA_PIN,
                          GPIO_PIN_RESET);
        HAL_Delay(I2C_MASTER_RECOVERY_STEP_DELAY_MS);
        if (!i2c_master_release_scl()) {
            recovered = false;
        } else {
            HAL_Delay(I2C_MASTER_RECOVERY_STEP_DELAY_MS);
            HAL_GPIO_WritePin(I2C_MASTER_GPIO,
                              I2C_MASTER_SDA_PIN,
                              GPIO_PIN_SET);
            HAL_Delay(I2C_MASTER_RECOVERY_STEP_DELAY_MS);
            if (HAL_GPIO_ReadPin(I2C_MASTER_GPIO,
                                 I2C_MASTER_SDA_PIN) == GPIO_PIN_RESET) {
                recovered = false;
            }
        }
    }

    /* HAL_I2C_Init calls HAL_I2C_MspInit because DeInit put the handle back
       into RESET state; this restores PB6/PB7 to I2C alternate-function mode. */
    if (HAL_I2C_Init(&g_i2c) != HAL_OK) {
        return I2C_MASTER_BUS_ERROR;
    }

    return recovered ? I2C_MASTER_OK : I2C_MASTER_BUS_ERROR;
}

i2c_master_status_t i2c_master_probe(uint8_t address_7bit,
                                    uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if (address_7bit > 0x7fu) {
        return I2C_MASTER_INVALID_ARGUMENT;
    }
    status = HAL_I2C_IsDeviceReady(&g_i2c,
                                   i2c_master_hal_address(address_7bit),
                                   1u,
                                   timeout_ms);
    return i2c_master_status_from_hal(status);
}

i2c_master_status_t i2c_master_write(uint8_t address_7bit,
                                    const uint8_t *data,
                                    uint16_t length,
                                    uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if (!i2c_master_arguments_valid(address_7bit, data, length)) {
        return I2C_MASTER_INVALID_ARGUMENT;
    }
    status = HAL_I2C_Master_Transmit(&g_i2c,
                                     i2c_master_hal_address(address_7bit),
                                     (uint8_t *)data,
                                     length,
                                     timeout_ms);
    return i2c_master_status_from_hal(status);
}

i2c_master_status_t i2c_master_read(uint8_t address_7bit,
                                   uint8_t *data,
                                   uint16_t length,
                                   uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if (!i2c_master_arguments_valid(address_7bit, data, length)) {
        return I2C_MASTER_INVALID_ARGUMENT;
    }
    status = HAL_I2C_Master_Receive(&g_i2c,
                                    i2c_master_hal_address(address_7bit),
                                    data,
                                    length,
                                    timeout_ms);
    return i2c_master_status_from_hal(status);
}

i2c_master_status_t i2c_master_register_write(
    uint8_t address_7bit,
    uint16_t register_address,
    i2c_master_register_width_t register_width,
    const uint8_t *data,
    uint16_t length,
    uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if (!i2c_master_arguments_valid(address_7bit, data, length) ||
        ((register_width != I2C_MASTER_REGISTER_8BIT) &&
         (register_width != I2C_MASTER_REGISTER_16BIT))) {
        return I2C_MASTER_INVALID_ARGUMENT;
    }
    status = HAL_I2C_Mem_Write(&g_i2c,
                               i2c_master_hal_address(address_7bit),
                               register_address,
                               i2c_master_hal_register_width(register_width),
                               (uint8_t *)data,
                               length,
                               timeout_ms);
    return i2c_master_status_from_hal(status);
}

i2c_master_status_t i2c_master_register_read(
    uint8_t address_7bit,
    uint16_t register_address,
    i2c_master_register_width_t register_width,
    uint8_t *data,
    uint16_t length,
    uint32_t timeout_ms)
{
    HAL_StatusTypeDef status;

    if (!i2c_master_arguments_valid(address_7bit, data, length) ||
        ((register_width != I2C_MASTER_REGISTER_8BIT) &&
         (register_width != I2C_MASTER_REGISTER_16BIT))) {
        return I2C_MASTER_INVALID_ARGUMENT;
    }
    status = HAL_I2C_Mem_Read(&g_i2c,
                              i2c_master_hal_address(address_7bit),
                              register_address,
                              i2c_master_hal_register_width(register_width),
                              data,
                              length,
                              timeout_ms);
    return i2c_master_status_from_hal(status);
}
