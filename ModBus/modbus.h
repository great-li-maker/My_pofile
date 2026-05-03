#ifndef __MODBUS_H
#define __MODBUS_H

#include "modbusCRC.h"
#include "modbus_usart.h"
#include <string.h>

#define REG_NUM 8

typedef struct{
	u8 rcbuf[100]; //MODBUS接收缓冲区
	u16 timout;    //MODBUS接收数据定时时间
	u8 recount;    //接收字节个数
	u8 timrun;     //定时器是否超时
	u8 reflag;     //收到一帧数据标志
	u8 Sendbuf[100]; //MODBUS发送缓冲区
}MODBUS;

void Modbus_Init(void);
extern MODBUS modbus;
void Modbus_Event(void);
void Modbus_fun3(void);
void Modbus_fun6(void); 
void Modbus_fun4(uint16_t slaveadd, uint16_t startadd, uint16_t len);




#endif
