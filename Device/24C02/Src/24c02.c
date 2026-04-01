#include "24c02.h"
#include "stdio.h"



void MT24C02_WriteTest(void)
{
	u8 ack = 1;
	u8 timeout = 100;
	do {
		timeout--;
		IIC_Start();
		IIC_Send_Byte(MT2402_OPT_W);
		ack = IIC_Wait_Ack();
	} while(ack == 1 && timeout>0);
	if(ack== 1&& timeout == 0) {
		printf("timeout\r\n");
	}
	IIC_Send_Byte(0x00);
	ack |= IIC_Wait_Ack(); ack<<=1;
	IIC_Send_Byte(0x34);
	ack |= IIC_Wait_Ack(); ack<<=1;
	IIC_Stop();
	printf("ack=%.4x\r\n", ack);
}


void MT24C02_ReadTest(void)
{
	u8 ack = 0;
	IIC_Start();
	IIC_Send_Byte(MT2402_OPT_W);
	ack |= IIC_Wait_Ack(); ack<<=1;
	IIC_Send_Byte(0x00);
	ack |= IIC_Wait_Ack(); ack<<=1;

	IIC_Start();
	IIC_Send_Byte(MT2402_OPT_R);
	ack |= IIC_Wait_Ack(); ack<<=1;
	u8 byte = IIC_Read_Byte(0);
	IIC_Stop();
	printf("ack=%.4x\r\n", ack);
	printf("ROM Test=%.4x\r\n", byte);
}

void MT24C02_Init(void)
{
	IIC_Init(); // initialize IIC
	MT24C02_WriteTest();
	delay_ms(100);
	MT24C02_ReadTest();
}
