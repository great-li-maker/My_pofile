#include "modbus.h"

MODBUS modbus; //Modbus字节队列定义
extern uint16_t Reg[];

/*
因为波特率 9600;
1位数据的时间为 1000000us / 9600 bit/s = 104us
一个字节为 104us * 10位 = 1040us
所以MODBUS确定一帧数据构成的时间为 1040us * 3.5 = 3.64ms ->10ms
*/

/**
 * @brief  Modbus初始化
 * @param  无
 * @retval 无
 */
void Modbus_Init()
{
	
	modbus.reflag = 0;
	RS485_Init();
}


/**
 * @brief  读取保持寄存器（功能码04）
 * @param  slaveadd 从机地址，范围：0~255
 * @param  startadd 起始地址，范围：0~65535
 * @param  len 读取寄存器长度，范围：0~65535
 * @retval 无
 */
void Modbus_fun4(uint16_t slaveadd, uint16_t startadd, uint16_t len)
{
	uint16_t i = 0, j;
	uint16_t crc;
	
	modbus.Sendbuf[i++] = slaveadd;
	modbus.Sendbuf[i++] = 0x04;
	modbus.Sendbuf[i++] = startadd/256;
	modbus.Sendbuf[i++] = startadd%256;
	modbus.Sendbuf[i++] = len/256;
	modbus.Sendbuf[i++] = len%256;
	
	crc = ModBusCRC16(modbus.Sendbuf, i);
	
	modbus.Sendbuf[i++] = crc/256;
	modbus.Sendbuf[i++] = crc%256;	
	
	for(j = 0; j < i; j++)
	{
		RS485_SendByte(modbus.Sendbuf[j]);
	}
	
	RS485_RT_0;
	modbus.timrun = 1;
	modbus.timout = 0;
}
	
/**
 * @brief  Modbus事件处理
 * @param  无
 * @retval 无
 */
void Modbus_Event(void)
{
	uint16_t crc;
	uint16_t re_crc;

	/* 检查是否接收到数据，reflag=0表示无数据，直接返回 */
	if(modbus.reflag == 0)
	{
		return;
	}

	/* 检查接收数据长度，最小Modbus帧：地址(1) + 功能码(1) + CRC(2) = 4字节，此处判断<5表示数据异常 */
	if(modbus.recount < 5)
	{
		memset(modbus.rcbuf, 0, 100);
		modbus.recount = 0;
		modbus.reflag = 0;
		return;
	}

	/* 计算接收数据（出去后两位校验码，所以-2）的CRC校验码，与帧末尾的CRC进行对比 */
	crc = ModBusCRC16(&modbus.rcbuf[0], modbus.recount - 2);
	re_crc = modbus.rcbuf[modbus.recount - 2] * 256 + modbus.rcbuf[modbus.recount - 1];

	/* CRC校验通过 */
	if(crc == re_crc)
	{
		/* 功能码0x04：读取保持寄存器响应 */
		if(modbus.rcbuf[1] == 0x04)
		{
			uint8_t byte_count = modbus.rcbuf[2];
			uint16_t i;

			/* 验证数据长度是否匹配：起始地址(1) + 功能码(1) + 字节数(1) + 数据(n) + CRC(2) */
			if((3 + byte_count + 2) > modbus.recount)
			{
				memset(modbus.rcbuf, 0, 100);
				modbus.recount = 0;
				modbus.reflag = 0;
				return;
			}

			/* 将接收到的数据写入寄存器数组，每个寄存器占2个字节（Big Endian格式） */
			for(i = 0; i < byte_count/2 && i < REG_NUM; i++)
			{
				Reg[i] = modbus.rcbuf[3 + i*2] * 256 + modbus.rcbuf[4 + i*2];
			}
		}
		/* 功能码0x84：读取保持寄存器错误响应（此处暂未处理） */
		else if(modbus.rcbuf[1] == 0x84)
		{

		}
	}
	/* 从机地址为0时为广播命令，无需处理（此处暂未处理） */
	else if(modbus.rcbuf[0] == 0)
	{

	}

	/* 处理完成后清空接收缓冲区，准备接收下一帧数据 */
	memset(modbus.rcbuf, 0, 100);
	modbus.recount = 0;
	modbus.reflag = 0;
}





