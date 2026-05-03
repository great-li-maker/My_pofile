#ifndef __MODBUS_USART_H
#define __MODBUS_USART_H

#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>

#define RS485_RT_1 GPIO_SetBits(GPIOA, GPIO_Pin_5)//485·¢ËÍ×´Ì¬
#define RS485_RT_0 GPIO_ResetBits(GPIOA, GPIO_Pin_5)//485½ÓÊÕ×´Ì¬

void RS485_Init(void);
void RS485_SendByte(uint8_t Byte);
void USART1_IRQHandler(void);

#endif
