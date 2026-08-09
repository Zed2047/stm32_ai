#ifndef __SPI_DRIVER_H
#define __SPI_DRIVER_H

#include "stm32f10x.h"

#define NM25Q128_OK             0
#define NM25Q128_ERROR_TIMEOUT  1
#define NM25Q128_ERROR_ARGUMENT 2

#define NM25Q128_JEDEC_MANUFACTURER 0x52
#define NM25Q128_JEDEC_TYPE         0x21
#define NM25Q128_JEDEC_CAPACITY     0x18

#define NM25Q128_PAGE_SIZE   256U
#define NM25Q128_SECTOR_SIZE 4096U

void SPI2_Init(void);
uint8_t SPI2_TransferByte(uint8_t data);

void NM25Q128_WakeupAndReset(void);
void NM25Q128_ReadJedecID(uint8_t *manufacturer,
                         uint8_t *memory_type,
                         uint8_t *capacity);
uint8_t NM25Q128_ReadStatus1(void);
uint8_t NM25Q128_SectorErase(uint32_t addr);
uint8_t NM25Q128_PageProgram(uint32_t addr,
                            const uint8_t *data,
                            uint16_t len);
uint8_t NM25Q128_ReadData(uint32_t addr, uint8_t *data, uint16_t len);

#endif
