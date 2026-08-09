#include "stm32f10x.h"
#include "delay.h"
#include "usart_driver.h"
#include "i2c_driver.h"
#include "mpu6050_driver.h"

static void USART1_SendHexByte(uint8_t byte)
{
    char hex[] = "0123456789ABCDEF";
    USART1_SendByte(hex[byte >> 4]);
    USART1_SendByte(hex[byte & 0x0F]);
}

static void USART1_SendInt16(int16_t val)
{
    char buf[7];
    uint8_t i = 0;
    uint16_t v;

    if (val < 0)
    {
        USART1_SendByte('-');
        v = (uint16_t)(-val);
    }
    else
    {
        v = (uint16_t)val;
    }

    if (v == 0)
    {
        USART1_SendByte('0');
        return;
    }

    while (v > 0)
    {
        buf[i++] = (char)((v % 10) + '0');
        v /= 10;
    }

    while (i > 0)
        USART1_SendByte(buf[--i]);
}

int main(void)
{
    uint8_t id;
    uint8_t status;
    int16_t ax, ay, az, gx, gy, gz;

    delay_init();
    USART1_Init();
    I2C1_Init();

    USART1_SendString("=== MPU6050 I2C Test ===\r\n");

    /* 1. 先确认 I2C 通信和芯片身份。 */
    status = MPU6050_ReadWhoAmI(&id);
    if (status != I2C_DRIVER_OK)
    {
        USART1_SendString("ERROR: I2C timeout. Check VCC/GND/PB6/PB7/AD0.\r\n");
        while (1);
    }

    USART1_SendString("WHO_AM_I: 0x");
    USART1_SendHexByte(id);
    USART1_SendString("\r\n");

    if (id != 0x68)
    {
        USART1_SendString("ERROR: MPU6050 not found\r\n");
        while (1);
    }
    USART1_SendString("MPU6050 OK!\r\n");

    /* 2. 唤醒 MPU6050。 */
    status = MPU6050_Init();
    if (status != I2C_DRIVER_OK)
    {
        USART1_SendString("ERROR: Failed to wake MPU6050\r\n");
        while (1);
    }
    USART1_SendString("MPU6050 woken up.\r\n\r\n");

    while (1)
    {
        status = MPU6050_ReadAccel(&ax, &ay, &az);
        if (status == I2C_DRIVER_OK)
            status = MPU6050_ReadGyro(&gx, &gy, &gz);

        if (status != I2C_DRIVER_OK)
        {
            USART1_SendString("ERROR: I2C read timeout\r\n");
            delay_ms(500);
            continue;
        }

        USART1_SendString("Accel: X="); USART1_SendInt16(ax);
        USART1_SendString(" Y=");       USART1_SendInt16(ay);
        USART1_SendString(" Z=");       USART1_SendInt16(az);
        USART1_SendString("  |  Gyro: X="); USART1_SendInt16(gx);
        USART1_SendString(" Y=");           USART1_SendInt16(gy);
        USART1_SendString(" Z=");           USART1_SendInt16(gz);
        USART1_SendString("\r\n");

        delay_ms(500);
    }
}
