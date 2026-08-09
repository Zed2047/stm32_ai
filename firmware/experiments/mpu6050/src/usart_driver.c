#include "stm32f10x_conf.h"
#include "usart_driver.h"
void USART1_Init(void){
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1|RCC_APB2Periph_GPIOA,ENABLE);

    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_Init(GPIOA,&GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA,&GPIO_InitStructure);

    uint32_t baud=115200; //波特率
    USART_InitStructure.USART_BaudRate=baud;
    USART_InitStructure.USART_WordLength=USART_WordLength_8b;
    USART_InitStructure.USART_StopBits=USART_StopBits_1;
    USART_InitStructure.USART_Parity=USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode=USART_Mode_Tx|USART_Mode_Rx;
    USART_Init(USART1,&USART_InitStructure);
    USART_Cmd(USART1,ENABLE);
}
void USART1_SendByte(uint8_t data){
    while(USART_GetFlagStatus(USART1, USART_FLAG_TXE)==RESET); //有数据，等待
    USART_SendData(USART1,data);  //发送
    while(USART_GetFlagStatus(USART1, USART_FLAG_TC)==RESET);  //等发送成功
}
void USART1_SendString(char *str){
    while(*str){  //当前指向的字符不为'\0'(ASCII=0)
        USART1_SendByte(*str++);
    }
}
