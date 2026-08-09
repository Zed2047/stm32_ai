#ifndef __MPU6050_DRIVER_H
#define __MPU6050_DRIVER_H
#include "stm32f10x.h"

#define MPU6050_ADDR  0xD0
#define MPU6050_WHO_AM_I   0x75
#define MPU6050_PWR_MGMT1  0x6B
#define MPU6050_ACCEL_XOUT 0x3B
#define MPU6050_GYRO_XOUT  0x43

uint8_t MPU6050_Init(void);
uint8_t MPU6050_ReadWhoAmI(uint8_t *id);
uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);
uint8_t MPU6050_ReadGyro(int16_t *gx, int16_t *gy, int16_t *gz);

#endif
