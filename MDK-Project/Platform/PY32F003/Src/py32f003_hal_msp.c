#include "main.h"
#include "i2c_master_board.h"

/* PB6/PB7 are the generic I2C master bus; the board has external pull-ups. */
void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef gpio = {0};
    if (hi2c->Instance != I2C) return;
    __HAL_RCC_I2C_CLK_ENABLE();
    I2C_MASTER_GPIO_CLK_EN();
    gpio.Pin = I2C_MASTER_PINS;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = I2C_MASTER_GPIO_AF;
    HAL_GPIO_Init(I2C_MASTER_GPIO, &gpio);
    __HAL_RCC_I2C_FORCE_RESET();
    __HAL_RCC_I2C_RELEASE_RESET();
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C) return;
    __HAL_RCC_I2C_FORCE_RESET();
    __HAL_RCC_I2C_RELEASE_RESET();
    __HAL_RCC_I2C_CLK_DISABLE();
    HAL_GPIO_DeInit(I2C_MASTER_GPIO, I2C_MASTER_PINS);
}
