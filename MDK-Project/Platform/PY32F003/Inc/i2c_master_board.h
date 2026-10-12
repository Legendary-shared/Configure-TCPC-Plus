#ifndef I2C_MASTER_BOARD_H
#define I2C_MASTER_BOARD_H

/* PY32F003F18P6-E (TSSOP20): PB6=SCL, PB7=SDA.
 * The board provides the external pull-up resistors required by I2C. */
#define I2C_MASTER_GPIO           GPIOB
#define I2C_MASTER_SCL_PIN        GPIO_PIN_6
#define I2C_MASTER_SDA_PIN        GPIO_PIN_7
#define I2C_MASTER_PINS           (I2C_MASTER_SCL_PIN | I2C_MASTER_SDA_PIN)
#define I2C_MASTER_GPIO_AF        GPIO_AF6_I2C
#define I2C_MASTER_GPIO_CLK_EN()  __HAL_RCC_GPIOB_CLK_ENABLE()

#endif
