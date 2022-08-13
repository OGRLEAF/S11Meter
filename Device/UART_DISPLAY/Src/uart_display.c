#include "uart_display.h"
#include "stdio.h"

extern UART_HandleTypeDef huart3;
UART_HandleTypeDef *display_uart = &huart3;
UARTDisplayCmd display_cmd = {{{0x5a, 0xa5}}};

void UART_Display_Init(void)
{
	USART3_UART_Init();
}


void UART_Display_Reset(void)
{
	// reset
	//u8 reset_cmd[] = {0x5a, 0xa5, 0x07, 0x82, 0x00, 0x04, 0x55, 0xaa, 0x5a, 0xa5};
	u8 reset_cmd[] = {0x55, 0xaa, 0x5a, 0xa5};
	u8 read_buffer[4];
	u8 attempt = 10;
	UART_Display_Write(DISPLAY_ADDR_RESET, 4, reset_cmd);
	//UART_Display_Receive();
	while((attempt--)>0) {
		delay_ms(100);
		if(UART_Display_Read(DISPLAY_ADDR_CONFIG, 2, read_buffer)>=0){;
			printf("Read display configuration: 0x%08x\r\n", * (unsigned int *)read_buffer);
			break;
		}
	}
	read_buffer[0] = 0x5a;
	read_buffer[3] = (read_buffer[3] & 0b11111100) | 0b10;
	printf("Set display configuration set to 0x%08x\r\n", * (unsigned int *)read_buffer);
	UART_Display_Write(DISPLAY_ADDR_CONFIG, 4, read_buffer);
}


u8 UART_Display_SendCmd(u16 addr, u8 opt, u8 length, u8 * data)
{
	UARTDisplayCmd * cmd = &display_cmd;
	if (length > 249) return 0;
	cmd->header.length = 1 + 2 + length;
	cmd->header.opt = opt;
	cmd->header.address = addr>>8 | addr<<8;
	memcpy(&cmd->data, data, length);
	HAL_UART_Transmit(display_uart, (u8 *) cmd, length + sizeof(UARTDisplayCmdHeader), 1000);
//	if(opt==DISPLAY_WRITE_CMD){
//		for(int i=0;i<length + sizeof(UARTDisplayCmdHeader);i++){
//			printf("%02x ", ((u8*) cmd)[i]);
//		}
//		printf("\r\n");
//	}
	return 1;
}

u8 UART_Display_Receive(void)
{
	UARTDisplayCmdHeader * cmd_header = &display_cmd.header;
	HAL_StatusTypeDef ret = HAL_UART_Receive(display_uart, (u8 *) cmd_header, sizeof(UARTDisplayCmdHeader), 1000);
	if(ret!=HAL_OK) return 0;
	u16 addr = cmd_header->address;
	cmd_header->address = addr>>8 | addr<<8;
	u8 ret_length = cmd_header->length - 3;
	if(ret_length>0)
		ret = HAL_UART_Receive(display_uart, display_cmd.data, ret_length, 1000);

	if(ret==HAL_OK){
		return 1;
	}
	return 0;
}

u8 UART_Display_Write(u16 addr, u16 length, u8 *data)
{
	u8 ret;
	u8 section_length;
	u8 end = 1;
	u16 addr_delta;
//	for(int i=0;i<length;i++){
//		printf("%02x ", data[i]);
//	}
//	printf("\r\n");
	while(end) {
		if(length>DISPLAY_MAX_DATA_LENGTH) {
			section_length = DISPLAY_MAX_DATA_LENGTH;
			length -= DISPLAY_MAX_DATA_LENGTH;
		}else {
			section_length = length;
			end = 0;
		}
		UART_Display_SendCmd(addr, DISPLAY_WRITE_CMD, section_length, data);
		ret = UART_Display_Receive();
		//printf("addr=%04x length=%d section_length=%d\r\n", addr, length, section_length);
		addr_delta = (section_length>>1);
		addr += addr_delta;

		data += addr_delta<<1;
	}
	return ret;
}

short UART_Display_Read(u16 addr, u8 length, u8 *data)
{
	if(length > 0x7c) return 0;
	UART_Display_SendCmd(addr, DISPLAY_READ_CMD, 1, &length);
	if(UART_Display_Receive()){
		u8 read_length = display_cmd.data[0];
		if(read_length>0) {
			memcpy(data, display_cmd.data + 1, read_length*2);
		}
		return read_length*2;
	}
	return -1;
}

