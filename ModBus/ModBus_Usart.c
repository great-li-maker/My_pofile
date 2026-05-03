#include "modbus_usart.h"

/**
 * @brief  RS485初始化函数
 * @note   初始化USART1为Modbus RTU模式，配置DMA收发，使用IDLE中断检测接收完成
 * @param  无
 * @retval 无
 */
void RS485_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	/*RS485_RT:PA5*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin =	GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	RS485_RT_1; //默认发送模式
	
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);
	
	// 配置DMA，设置DMA1_Channel5为USART1的RX通道
	DMA_InitTypeDef DMA_InitStructure;
	DMA_DeInit(DMA1_Channel5);  // USART1 RX 对应 DMA1_Channel5
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;  // 外设地址为USART1数据寄存器
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)RxBuffer;  // 内存缓冲区地址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;  // 外设作为数据源
	DMA_InitStructure.DMA_BufferSize = RX_BUFFER_SIZE;  // 缓冲区大小
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  // 外设地址不递增
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  // 内存地址递增
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  // 外设数据宽度
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;  // 内存数据宽度
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;  // 循环传输模式
	DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;  // 非常高优先级
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  // 禁止内存到内存
	DMA_Init(DMA1_Channel5, &DMA_InitStructure);
	DMA_Cmd(DMA1_Channel5, ENABLE);  // 使能DMA
	
	// 配置DMA，设置DMA1_Channel4为USART1的TX通道
	DMA_DeInit(DMA1_Channel4);  // USART1 TX 对应 DMA1_Channel4
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)TxBuffer;  // 发送缓冲区地址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;  // 内存作为数据源
	DMA_InitStructure.DMA_BufferSize = TX_BUFFER_SIZE;
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;  // 正常模式
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
	DMA_Init(DMA1_Channel4, &DMA_InitStructure);
	
	USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);
	USART_DMACmd(USART1, USART_DMAReq_Tx, ENABLE);	
	
	USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART1, ENABLE);
}


/**
 * @brief  RS485发送数据（DMA模式）
 * @note   使用DMA通道4将数据通过USART1发送，适用于大量数据的高速传输
 * @param  data 指向发送数据缓冲区的指针
 * @param  len  发送数据长度
 * @retval 无
 */
void RS485_SendData_DMA(uint8_t *data, uint16_t len)
{	
	RS485_RT_1;  // 设置RS485为发送模式
	
	for (uint16_t i = 0; i < len; i++)  // 将数据复制到发送缓冲区
	{
		TxBuffer[i] = data[i];
	}
	
	DMA_ClearFlag(DMA1_FLAG_TC4 | DMA1_FLAG_HT4 | DMA1_FLAG_TE4);  // 清除DMA传输完成、半满、错误标志
	
	DMA_Cmd(DMA1_Channel4, DISABLE);  // 失能DMA通道4
	DMA_SetCurrDataCounter(DMA1_Channel4, len);  // 设置发送数据长度
	DMA_Cmd(DMA1_Channel4, ENABLE);  // 使能DMA通道4，开始发送
	
	// 等待DMA传输完成
	while (DMA_GetFlagStatus(DMA1_FLAG_TC4) == RESET);  
	DMA_ClearFlag(DMA1_FLAG_TC4);  // 清除传输完成标志
	
	// 等待USART1发送完成
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
	
	RS485_RT_0;  // 设置RS485为接收模式
}


