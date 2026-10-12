#ifndef I2C_MASTER_H
#define I2C_MASTER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define I2C_MASTER_BUS_SPEED_HZ       100000u
#define I2C_MASTER_DEFAULT_TIMEOUT_MS 25u

typedef enum {
    I2C_MASTER_OK = 0,
    I2C_MASTER_INVALID_ARGUMENT,
    I2C_MASTER_BUSY,
    I2C_MASTER_NACK,
    I2C_MASTER_TIMEOUT,
    I2C_MASTER_ARBITRATION_LOST,
    I2C_MASTER_BUS_ERROR
} i2c_master_status_t;

typedef enum {
    I2C_MASTER_REGISTER_8BIT = 1,
    I2C_MASTER_REGISTER_16BIT = 2
} i2c_master_register_width_t;

/* All slave addresses passed to this interface are unshifted 7-bit values. */
i2c_master_status_t i2c_master_init(void);
i2c_master_status_t i2c_master_recover_bus(void);
i2c_master_status_t i2c_master_probe(uint8_t address_7bit,
                                     uint32_t timeout_ms);
i2c_master_status_t i2c_master_write(uint8_t address_7bit,
                                    const uint8_t *data,
                                    uint16_t length,
                                    uint32_t timeout_ms);
i2c_master_status_t i2c_master_read(uint8_t address_7bit,
                                   uint8_t *data,
                                   uint16_t length,
                                   uint32_t timeout_ms);
i2c_master_status_t i2c_master_register_write(
    uint8_t address_7bit,
    uint16_t register_address,
    i2c_master_register_width_t register_width,
    const uint8_t *data,
    uint16_t length,
    uint32_t timeout_ms);
i2c_master_status_t i2c_master_register_read(
    uint8_t address_7bit,
    uint16_t register_address,
    i2c_master_register_width_t register_width,
    uint8_t *data,
    uint16_t length,
    uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
