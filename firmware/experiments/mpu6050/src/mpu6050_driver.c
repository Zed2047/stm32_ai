#include "stm32f10x_conf.h"
#include "i2c_driver.h"
#include "mpu6050_driver.h"

uint8_t MPU6050_Init(void)
{
    /* 退出睡眠模式，使用内部 8MHz 时钟。 */
    return I2C1_WriteByte(MPU6050_ADDR, MPU6050_PWR_MGMT1, 0x00);
}

uint8_t MPU6050_ReadWhoAmI(uint8_t *id)
{
    return I2C1_ReadBytes(MPU6050_ADDR, MPU6050_WHO_AM_I, id, 1);
}

uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];
    uint8_t status;

    status = I2C1_ReadBytes(MPU6050_ADDR, MPU6050_ACCEL_XOUT, buf, 6);
    if (status != I2C_DRIVER_OK)
        return status;

    *ax = (int16_t)((buf[0] << 8) | buf[1]);
    *ay = (int16_t)((buf[2] << 8) | buf[3]);
    *az = (int16_t)((buf[4] << 8) | buf[5]);
    return I2C_DRIVER_OK;
}

uint8_t MPU6050_ReadGyro(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[6];
    uint8_t status;

    status = I2C1_ReadBytes(MPU6050_ADDR, MPU6050_GYRO_XOUT, buf, 6);
    if (status != I2C_DRIVER_OK)
        return status;

    *gx = (int16_t)((buf[0] << 8) | buf[1]);
    *gy = (int16_t)((buf[2] << 8) | buf[3]);
    *gz = (int16_t)((buf[4] << 8) | buf[5]);
    return I2C_DRIVER_OK;
}
