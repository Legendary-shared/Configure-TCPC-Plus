#ifndef PY32F003_I2C_MASTER_HAL_CONF_H
#define PY32F003_I2C_MASTER_HAL_CONF_H

/* PY32F003 build configuration for an 8 MHz HSI and a polled I2C master. */
#define HAL_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_I2C_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED /* Link dependency of the vendor I2C driver. */
#define HAL_CORTEX_MODULE_ENABLED
#define HSI_VALUE 8000000U
#define HSE_VALUE 24000000U
#define HSE_STARTUP_TIMEOUT 200U
#define LSI_VALUE 32768U
#define LSE_VALUE 32768U
#define LSE_STARTUP_TIMEOUT 5000U
#define VDD_VALUE 3300U
#define TICK_INT_PRIORITY 3U
#define USE_RTOS 0U
#define PREFETCH_ENABLE 0U

#include "py32f0xx_hal_rcc.h"
#include "py32f0xx_hal_flash.h"
#include "py32f0xx_hal_gpio.h"
/* The vendor I2C handle contains DMA types; transfers remain polling based. */
#include "py32f0xx_hal_dma.h"
#include "py32f0xx_hal_i2c.h"
#include "py32f0xx_hal_cortex.h"
#define assert_param(expr) ((void)0U)
#endif
