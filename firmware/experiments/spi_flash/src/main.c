#include "stm32f10x.h"
#include "delay.h"
#include "usart_driver.h"
#include "spi_driver.h"

/*
 * NM25Q128 容量为 16MB，最后一个 4KB 扇区从 0xFFF000 开始。
 * 本测试会擦除该扇区，不再反复破坏地址 0x000000 的内容。
 */
#define NM25Q128_TEST_ADDRESS 0xFFF000UL

static void USART1_SendHexByte(uint8_t byte)
{
    char hex[] = "0123456789ABCDEF";
    USART1_SendByte(hex[byte >> 4]);
    USART1_SendByte(hex[byte & 0x0F]);
}

static uint8_t BuffersEqual(const uint8_t *left,
                            const uint8_t *right,
                            uint16_t len)
{
    uint16_t i;

    for (i = 0; i < len; i++)
    {
        if (left[i] != right[i])
            return 0;
    }

    return 1;
}

int main(void)
{
    uint8_t manufacturer;
    uint8_t memory_type;
    uint8_t capacity;
    uint8_t status;
    uint8_t tx_buf[] = "Hello NM25Q128! This is Zed";
    uint8_t rx_buf[sizeof(tx_buf)] = {0};

    delay_init();
    USART1_Init();
    SPI2_Init();

    USART1_SendString("=== NM25Q128 SPI2 Test ===\r\n");

    NM25Q128_WakeupAndReset();
    NM25Q128_ReadJedecID(&manufacturer, &memory_type, &capacity);

    USART1_SendString("JEDEC ID: ");
    USART1_SendHexByte(manufacturer);
    USART1_SendByte(' ');
    USART1_SendHexByte(memory_type);
    USART1_SendByte(' ');
    USART1_SendHexByte(capacity);
    USART1_SendString("\r\n");

    if ((manufacturer != NM25Q128_JEDEC_MANUFACTURER) ||
        (memory_type != NM25Q128_JEDEC_TYPE) ||
        (capacity != NM25Q128_JEDEC_CAPACITY))
    {
        USART1_SendString("ERROR: Expected NM25Q128 JEDEC ID 52 21 18\r\n");
        while (1);
    }

    status = NM25Q128_ReadStatus1();
    USART1_SendString("Status Register 1: ");
    USART1_SendHexByte(status);
    USART1_SendString("\r\n");
    USART1_SendString("NM25Q128 detected!\r\n\r\n");

    USART1_SendString("Erasing test sector 0xFFF000...\r\n");
    status = NM25Q128_SectorErase(NM25Q128_TEST_ADDRESS);
    if (status != NM25Q128_OK)
    {
        USART1_SendString("ERROR: Erase timeout\r\n");
        while (1);
    }
    USART1_SendString("Erase done.\r\n\r\n");

    USART1_SendString("Writing: ");
    USART1_SendString((char *)tx_buf);
    USART1_SendString("\r\n");

    status = NM25Q128_PageProgram(
        NM25Q128_TEST_ADDRESS,
        tx_buf,
        sizeof(tx_buf)
    );
    if (status != NM25Q128_OK)
    {
        USART1_SendString("ERROR: Program failed\r\n");
        while (1);
    }

    USART1_SendString("Reading back...\r\n");
    status = NM25Q128_ReadData(
        NM25Q128_TEST_ADDRESS,
        rx_buf,
        sizeof(rx_buf)
    );
    if (status != NM25Q128_OK)
    {
        USART1_SendString("ERROR: Read failed\r\n");
        while (1);
    }

    USART1_SendString("Read: ");
    USART1_SendString((char *)rx_buf);
    USART1_SendString("\r\n");

    if (BuffersEqual(tx_buf, rx_buf, sizeof(tx_buf)))
        USART1_SendString("\r\n*** PASS: NM25Q128 readback matches! ***\r\n");
    else
        USART1_SendString("\r\n*** FAIL: NM25Q128 readback mismatch ***\r\n");

    while (1);
}
