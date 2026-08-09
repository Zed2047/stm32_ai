#ifndef __USART_DRIVER_H
#define __USART_DRIVER_H
#include "stm32f10x.h"
void USART1_Init(void);
void USART1_SendByte(uint8_t data);
void USART1_SendString(char *str);
#endif
