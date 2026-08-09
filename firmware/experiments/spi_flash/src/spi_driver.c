#include "stm32f10x_conf.h"
#include "stm32f10x_spi.h"
#include "delay.h"
#include "spi_driver.h"

#define NM25Q128_CMD_WAKEUP          0xAB
#define NM25Q128_CMD_RESET_ENABLE    0x66
#define NM25Q128_CMD_RESET           0x99
#define NM25Q128_CMD_READ_JEDEC_ID   0x9F
#define NM25Q128_CMD_READ_STATUS1    0x05
#define NM25Q128_CMD_WRITE_ENABLE    0x06
#define NM25Q128_CMD_SECTOR_ERASE    0x20
#define NM25Q128_CMD_PAGE_PROGRAM    0x02
#define NM25Q128_CMD_READ_DATA       0x03

#define NM25Q128_STATUS_BUSY         0x01
#define NM25Q128_BUSY_POLL_LIMIT     500000UL

static void NM25Q128_Select(void)
{
    GPIO_ResetBits(GPIOB, GPIO_Pin_12);
}

static void NM25Q128_Deselect(void)
{
    GPIO_SetBits(GPIOB, GPIO_Pin_12);
}

static void NM25Q128_SendAddress(uint32_t addr)
{
    SPI2_TransferByte((uint8_t)(addr >> 16));
    SPI2_TransferByte((uint8_t)(addr >> 8));
    SPI2_TransferByte((uint8_t)addr);
}

static void NM25Q128_WriteEnable(void)
{
    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_WRITE_ENABLE);
    NM25Q128_Deselect();
}

static uint8_t NM25Q128_WaitReady(void)
{
    uint32_t poll_count = NM25Q128_BUSY_POLL_LIMIT;

    while ((NM25Q128_ReadStatus1() & NM25Q128_STATUS_BUSY) != 0)
    {
        if (poll_count-- == 0)
            return NM25Q128_ERROR_TIMEOUT;
    }

    return NM25Q128_OK;
}

void SPI2_Init(void)
{
    GPIO_InitTypeDef gpio;
    SPI_InitTypeDef spi;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
    RCC_APB2PeriphClockCmd(
        RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOG,
        ENABLE
    );

    /*
     * 板载无线接口与 Flash 共用 SPI2。
     * PG7=1、PG8=0 可禁止无线模块占用总线。
     */
    gpio.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOG, &gpio);
    GPIO_SetBits(GPIOG, GPIO_Pin_7);
    GPIO_ResetBits(GPIOG, GPIO_Pin_8);

    /* PB13=SCK，PB15=MOSI。 */
    gpio.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);

    /* PB14=MISO，按开发板官方配置使用上拉输入。 */
    gpio.GPIO_Pin = GPIO_Pin_14;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &gpio);

    /* PB12=Flash CS，低电平选中。 */
    gpio.GPIO_Pin = GPIO_Pin_12;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);
    NM25Q128_Deselect();

    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode = SPI_Mode_Master;
    spi.SPI_DataSize = SPI_DataSize_8b;
    spi.SPI_CPOL = SPI_CPOL_High;
    spi.SPI_CPHA = SPI_CPHA_2Edge;
    spi.SPI_NSS = SPI_NSS_Soft;
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_256;
    spi.SPI_FirstBit = SPI_FirstBit_MSB;
    spi.SPI_CRCPolynomial = 7;

    SPI_Init(SPI2, &spi);
    SPI_NSSInternalSoftwareConfig(SPI2, SPI_NSSInternalSoft_Set);
    SPI_Cmd(SPI2, ENABLE);

    /* 产生 8 个时钟并清除首次接收数据。 */
    SPI2_TransferByte(0xFF);
}

uint8_t SPI2_TransferByte(uint8_t data)
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI2, data);

    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET);
    return (uint8_t)SPI_I2S_ReceiveData(SPI2);
}

void NM25Q128_WakeupAndReset(void)
{
    NM25Q128_Deselect();
    delay_ms(5);

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_WAKEUP);
    NM25Q128_Deselect();
    delay_us(50);

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_RESET_ENABLE);
    NM25Q128_Deselect();
    delay_us(10);

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_RESET);
    NM25Q128_Deselect();
    delay_us(100);
}

void NM25Q128_ReadJedecID(uint8_t *manufacturer,
                         uint8_t *memory_type,
                         uint8_t *capacity)
{
    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_READ_JEDEC_ID);
    *manufacturer = SPI2_TransferByte(0xFF);
    *memory_type = SPI2_TransferByte(0xFF);
    *capacity = SPI2_TransferByte(0xFF);
    NM25Q128_Deselect();
}

uint8_t NM25Q128_ReadStatus1(void)
{
    uint8_t status;

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_READ_STATUS1);
    status = SPI2_TransferByte(0xFF);
    NM25Q128_Deselect();

    return status;
}

uint8_t NM25Q128_SectorErase(uint32_t addr)
{
    NM25Q128_WriteEnable();

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_SECTOR_ERASE);
    NM25Q128_SendAddress(addr);
    NM25Q128_Deselect();

    return NM25Q128_WaitReady();
}

uint8_t NM25Q128_PageProgram(uint32_t addr,
                            const uint8_t *data,
                            uint16_t len)
{
    uint16_t page_remaining;
    uint16_t write_len;
    uint16_t i;
    uint8_t status;

    if ((data == 0) && (len > 0))
        return NM25Q128_ERROR_ARGUMENT;

    while (len > 0)
    {
        page_remaining = NM25Q128_PAGE_SIZE - (uint16_t)(addr & 0xFF);
        write_len = (len < page_remaining) ? len : page_remaining;

        NM25Q128_WriteEnable();
        NM25Q128_Select();
        SPI2_TransferByte(NM25Q128_CMD_PAGE_PROGRAM);
        NM25Q128_SendAddress(addr);

        for (i = 0; i < write_len; i++)
            SPI2_TransferByte(data[i]);

        NM25Q128_Deselect();

        status = NM25Q128_WaitReady();
        if (status != NM25Q128_OK)
            return status;

        addr += write_len;
        data += write_len;
        len -= write_len;
    }

    return NM25Q128_OK;
}

uint8_t NM25Q128_ReadData(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == 0) && (len > 0))
        return NM25Q128_ERROR_ARGUMENT;

    NM25Q128_Select();
    SPI2_TransferByte(NM25Q128_CMD_READ_DATA);
    NM25Q128_SendAddress(addr);

    for (i = 0; i < len; i++)
        data[i] = SPI2_TransferByte(0xFF);

    NM25Q128_Deselect();
    return NM25Q128_OK;
}
