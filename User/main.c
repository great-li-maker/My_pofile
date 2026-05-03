#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "modbus.h"
#include "Timer.h"

#define TEMP_HUMI_SADD 1
#define MODBUS_INTERVAL 100

uint16_t Reg[REG_NUM] = {0};

int main(void)
{	
	Modbus_Init();
	Timer_Init();
	
	while (1)
	{
		Modbus_fun4(TEMP_HUMI_SADD, 0, 2);
		Modbus_Event();
		Delay_ms(MODBUS_INTERVAL);
	}
}


/**
 * @brief  定时器2中断服务函数（Modbus帧间隔检测）
 * @note   工作机制：
 *         1. 定时器每1ms触发一次中断
 *         2. 当 timrun=1 时，timout计数器开始累加
 *         3. 当 timout >= 8（连续8ms无新数据），判定一帧接收结束
 *         4. 此为"超时判定"，是帧结束双重判断的兜底机制
 *
 *         与串口中断配合原理：
 *         - 串口每收到一个字节 → timrun=1, timout=0（启动计时、重置计数器）
 *         - 定时器每1ms检查 → 如果 timrun=1 则 timout++
 *         - 如果8ms内串口没新数据 → timout达到8 → reflag=1 → 一帧结束
 *
 *         Modbus RTU规范：字符间隔 > 3.5个字符时间（9600波特下约3.64ms）
 *         此处用8ms作为安全阈值，确保一帧数据完全接收后才处理
 */
void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

		/* timrun=1 表示串口正在接收数据，启动超时计时 */
		if(modbus.timrun == 1)
		{
			modbus.timout++;  /* 超时计数器累加，每1ms执行一次 */

			/* 连续8ms无新数据，判定一帧接收结束（超时判定机制） */
			if(modbus.timout >= 8)
			{
				modbus.reflag = 1;  /* 置位接收完成标志 */
				modbus.timrun = 0;  /* 停止计时 */
			}
		}
	}
}

/**
 * @brief  串口1中断服务函数（Modbus数据接收）
 * @note   工作机制：
 *         1. 每收到一个字节触发一次中断
 *         2. 将数据存入接收缓冲区 rcbuf
 *         3. 重置超时计时器（告诉定时器"我还在接收数据"）
 *
 *         帧结束判定（双重判断机制）：
 *         - 方式一（快速判定）：收到足够字节数时立即结束
 *         - 方式二（超时判定）：连续8ms无新数据时结束（由定时器中断处理）
 *
 *         Modbus RTU帧格式：
 *         [地址1字节][功能码1字节][字节数1字节][数据n字节][CRC低1字节][CRC高1字节]
 *         最小帧：5字节（地址+功能码+CRC*2），已知byte_count可提前判定结束
 */
void USART1_IRQHandler(void)
{
	uint8_t sbuf;
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
	{
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
		sbuf = USART1->DR;  /* 读取接收到的字节 */

		/* 将数据存入接收缓冲区，recount记录已接收字节数 */
		modbus.rcbuf[modbus.recount++] = sbuf;

		/* 每收到一个字节 → 重启超时计时（"喂狗"操作）*/
		modbus.timrun = 1;   /* 启动定时器计时 */
		modbus.timout = 0;   /* 清除超时计数器 */

		/* ===== 方式一：快速判定（收到足够字节即结束）===== */
		if(modbus.recount >= 3)
		{
			uint8_t byte_count = modbus.rcbuf[2];  /* 提取数据区字节数 */

			/* 收到完整帧：地址(1) + 功能码(1) + 字节数(1) + 数据(byte_count) + CRC(2) = 5 + byte_count */
			if(modbus.recount >= (uint16_t)(5 + byte_count))
			{
				modbus.reflag = 1;   /* 立即置位接收完成标志 */
				modbus.timrun = 0;   /* 停止定时器计时（无需等待超时） */
			}
		}

		/* 缓冲区溢出保护 */
		if(modbus.recount >= sizeof(modbus.rcbuf))
		{
			modbus.reflag = 1;
			modbus.timrun = 0;
		}
	}
}
