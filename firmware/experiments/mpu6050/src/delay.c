#include "stm32f10x_conf.h"
#include "delay.h"
void delay_init(){
    TIM_TimeBaseInitTypeDef Tim_InitStructure;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
    Tim_InitStructure.TIM_Prescaler=72-1;
    Tim_InitStructure.TIM_Period=65535;
    Tim_InitStructure.TIM_CounterMode=TIM_CounterMode_Up;
    Tim_InitStructure.TIM_ClockDivision= TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2,&Tim_InitStructure);
    TIM_Cmd(TIM2,ENABLE);
}
void delay_ms(uint32_t ms){
    while(ms--){
        delay_us(1000);
    }
}

void delay_us(uint32_t us){
    uint16_t start=TIM_GetCounter(TIM2);
    while((uint16_t)(TIM_GetCounter(TIM2)-start)<us);
}
