#ifndef __MODBUS_USART_H
#define __MODBUS_USART_H

#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdarg.h>

#define RX_BUFFER_SIZE 100
#define TX_BUFFER_SIZE 100
extern uint8_t RxBuffer[RX_BUFFER_SIZE];
extern uint8_t TxBuffer[TX_BUFFER_SIZE];

#define RS485_RT_1 GPIO_SetBits(GPIOA, GPIO_Pin_5)
#define RS485_RT_0 GPIO_ResetBits(GPIOA, GPIO_Pin_5)

void RS485_Init(void);
void RS485_SendByte(uint8_t Byte);
void USART1_IRQHandler(void);
void RS485_SendData_DMA(uint8_t *data, uint16_t len);
#endif
