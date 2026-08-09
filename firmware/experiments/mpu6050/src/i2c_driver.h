#ifndef __I2C_DRIVER_H
#define __I2C_DRIVER_H
#include "stm32f10x.h"

#define I2C_DRIVER_OK          0
#define I2C_DRIVER_TIMEOUT     1
#define I2C_DRIVER_INVALID_ARG 2

void I2C1_Init(void);
uint8_t I2C1_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
uint8_t I2C1_ReadBytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len);

#endif
