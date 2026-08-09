#include "stm32f10x_conf.h"
#include "i2c_driver.h"
#include <stm32f10x_i2c.h>

#define I2C_WAIT_TIMEOUT 100000U

static uint8_t I2C1_WaitEvent(uint32_t event)
{
    uint32_t timeout = I2C_WAIT_TIMEOUT;

    while (I2C_CheckEvent(I2C1, event) == ERROR)
    {
        if (timeout-- == 0)
            return I2C_DRIVER_TIMEOUT;
    }

    return I2C_DRIVER_OK;
}

static uint8_t I2C1_WaitFlag(uint32_t flag, FlagStatus state)
{
    uint32_t timeout = I2C_WAIT_TIMEOUT;

    while (I2C_GetFlagStatus(I2C1, flag) != state)
    {
        if (timeout-- == 0)
            return I2C_DRIVER_TIMEOUT;
    }

    return I2C_DRIVER_OK;
}

static void I2C1_AbortTransfer(void)
{
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);

    if (I2C_GetFlagStatus(I2C1, I2C_FLAG_AF) == SET)
        I2C_ClearFlag(I2C1, I2C_FLAG_AF);
}

void I2C1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    I2C_InitTypeDef I2C_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB6=SCL，PB7=SDA，I2C 必须使用开漏输出。 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    I2C_DeInit(I2C1);
    I2C_InitStructure.I2C_ClockSpeed = 100000;
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &I2C_InitStructure);
    I2C_Cmd(I2C1, ENABLE);
}

uint8_t I2C1_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    if (I2C1_WaitFlag(I2C_FLAG_BUSY, RESET) != I2C_DRIVER_OK)
        return I2C_DRIVER_TIMEOUT;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) != I2C_DRIVER_OK)
        goto timeout;

    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Transmitter);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != I2C_DRIVER_OK)
        goto timeout;

    I2C_SendData(I2C1, reg_addr);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTING) != I2C_DRIVER_OK)
        goto timeout;

    I2C_SendData(I2C1, data);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != I2C_DRIVER_OK)
        goto timeout;

    I2C_GenerateSTOP(I2C1, ENABLE);
    return I2C_DRIVER_OK;

timeout:
    I2C1_AbortTransfer();
    return I2C_DRIVER_TIMEOUT;
}

static uint8_t I2C1_ReadOneByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data)
{
    volatile uint32_t clear_addr;

    if (I2C1_WaitFlag(I2C_FLAG_BUSY, RESET) != I2C_DRIVER_OK)
        return I2C_DRIVER_TIMEOUT;

    I2C_AcknowledgeConfig(I2C1, ENABLE);
    I2C_GenerateSTART(I2C1, ENABLE);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) != I2C_DRIVER_OK)
        goto timeout;

    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Transmitter);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != I2C_DRIVER_OK)
        goto timeout;

    I2C_SendData(I2C1, reg_addr);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != I2C_DRIVER_OK)
        goto timeout;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) != I2C_DRIVER_OK)
        goto timeout;

    /*
     * STM32F1 单字节接收顺序：
     * 先关闭 ACK，再清除 ADDR，随后立即产生 STOP。
     */
    I2C_AcknowledgeConfig(I2C1, DISABLE);
    I2C_Send7bitAddress(I2C1, dev_addr, I2C_Direction_Receiver);
    if (I2C1_WaitFlag(I2C_FLAG_ADDR, SET) != I2C_DRIVER_OK)
        goto timeout;

    clear_addr = I2C1->SR1;
    clear_addr = I2C1->SR2;
    (void)clear_addr;
    I2C_GenerateSTOP(I2C1, ENABLE);

    if (I2C1_WaitFlag(I2C_FLAG_RXNE, SET) != I2C_DRIVER_OK)
        goto timeout;

    *data = I2C_ReceiveData(I2C1);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return I2C_DRIVER_OK;

timeout:
    I2C1_AbortTransfer();
    return I2C_DRIVER_TIMEOUT;
}

uint8_t I2C1_ReadBytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    if ((buf == 0) || (len == 0))
        return I2C_DRIVER_INVALID_ARG;

    /*
     * 当前先逐字节读取，换取稳定、易排错。
     * 后续进入 100Hz 采样阶段时再改为连续突发读取。
     */
    for (i = 0; i < len; i++)
    {
        if (I2C1_ReadOneByte(dev_addr, (uint8_t)(reg_addr + i), &buf[i]) != I2C_DRIVER_OK)
            return I2C_DRIVER_TIMEOUT;
    }

    return I2C_DRIVER_OK;
}
