#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "modbus.h"

#define TEMP_HUMI_SADD 1
#define MODBUS_INTERVAL 100

uint8_t RxBuffer[RX_BUFFER_SIZE];
uint8_t TxBuffer[TX_BUFFER_SIZE];

uint16_t Reg[REG_NUM] = {0};
float TEMP;
float HUM;


int main(void)
{	
	Modbus_Init();
	
	while (1)
	{
		Modbus_fun4(TEMP_HUMI_SADD, 0, 2);
		Modbus_Event();
		
		TEMP = Reg[0] / 10.0f;
		HUM = Reg[1] / 10.0f;
		
		Delay_ms(MODBUS_INTERVAL);
	}
}



/**
 * @brief  USART1空闲中断处理函数
 * @note   当USART1检测到空闲线路时触发此中断，通常表示一帧数据接收完成
 *         该中断配合DMA使用，用于确定接收数据的长度
 * @param  无
 * @retval 无
 */
void USART1_IRQHandler(void)
{

	if (USART_GetITStatus(USART1, USART_IT_IDLE) == SET)
	{
		volatile uint32_t tmp;
		tmp = USART1->SR;  // 读取状态寄存器
		tmp = USART1->DR;  // 读取数据寄存器，清除IDLE标志
		(void)tmp;
			
		uint16_t current = RX_BUFFER_SIZE - DMA_GetCurrDataCounter(DMA1_Channel5);  // 计算当前DMA已接收的数据长度
		static uint16_t last = 0;  // 上一次接收的位置
		uint16_t len;  // 本次接收的数据长度
		
		if(current >= last)
			len = current - last;
		else
			len = RX_BUFFER_SIZE -last + current;
		
		if(len > 0 && modbus.reflag == 0)
		{	
			if(modbus.recount + len > RX_BUFFER_SIZE)
				len = RX_BUFFER_SIZE - modbus.recount;
			
			if(last + len <= RX_BUFFER_SIZE)
			{
				memcpy(&modbus.rcbuf[modbus.recount], &RxBuffer[last], len);
			}
			else
			{
				uint16_t firstpart = RX_BUFFER_SIZE - last;
				memcpy(&modbus.rcbuf[modbus.recount], &RxBuffer[last], firstpart);
				memcpy(&modbus.rcbuf[modbus.recount + firstpart], &RxBuffer[0], len - firstpart);
			}
			
			modbus.reflag = 1;
			modbus.recount += len;
		}
		
		last = current;
	}	
}
