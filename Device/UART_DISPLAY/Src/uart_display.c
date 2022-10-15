#include "uart_display.h"
#include "stdio.h"

void UART_Display_Receive_Callback(UART_HandleTypeDef * huart);
void UART_Display_Read_Callback(UART_HandleTypeDef * huart);
void UART_Display_Receive_IT(UART_HandleTypeDef *huart);
void UART_Display_Normalize_Cmd(UARTDisplayCmdHeader *header);

extern UART_HandleTypeDef huart3;
UART_HandleTypeDef *display_uart = &huart3;
UARTDisplayCmd display_cmd = {{{0x5a, 0xa5}}};

UARTDisplayTouchMap *touch_map[DISPLAY_DEFINED_KEYS];

u8 display_ret_buffer[9];
u8 display_requested = 0;


void UART_Display_Init(void)
{
	USART3_UART_Init();
	uart3_useRxListener(UART_Display_Read_Callback);

	for(int i=0;i<DISPLAY_DEFINED_KEYS;i++)
	{
		touch_map[i] = NULL;
	}
}

u16 touch_map_index = 0;
void UART_Display_SetTouchCallback(UARTDisplayTouchMap *touch)
{

	if(touch_map_index<DISPLAY_DEFINED_KEYS)
	{
		touch_map[touch_map_index] = touch;
		touch_map_index++;
	}
}

void UART_Display_HandleTouch(UARTDisplayReturn * touch_ret)
{
	u16 addr = touch_ret->header.address;
	for(int i=0;i<touch_map_index;i++)
	{
		if(addr == touch_map[i]->address)
		{
			if(touch_map[i]->var_p) // check if update address is set
			{
				DataType size = touch_map[i]->data_type;
				u8 * target = (u8 *) touch_map[i]->var_p;
				for(int j=0;j<(touch_ret->body.len<<1);j+=size) // copy value into configured address
				{
					for(int t=0;t<size;t++)
					{
						target[j + t] = touch_ret->body.data[j + size - 1 - t];
					}
				}
			}
			if(touch_map[i]->callback) // call callback function in first
			{
				touch_map[i]->callback(touch_ret);
			}
			break;
		}
	}
}

//void UART_Display_Receive_Callback(UART_HandleTypeDef * huart)
//{
//	int i=0;
//	i++;
//	HAL_UART_Receive(display_uart, display_ret_buffer + 1, 8, 1000);
//
//	u16 addr = display_ret_buffer[4]<<8 | display_ret_buffer[5];
//	u16 key_value = (display_ret_buffer[7]<<8 | display_ret_buffer[8]);
//	for(i=0;i<touch_map_index;i++)
//	{
//		if(addr == touch_map[i]->address)
//		{
//			if(touch_map[i]->callback)
//			{
//				touch_map[i]->callback(key_value);
//			}
//			break;
//		}
//	}
//
//	UART_Display_Receive_IT(huart);
//}

void UART_Display_Read_Callback(UART_HandleTypeDef * huart)
{
	//HAL_UART_Receive(display_uart, display_ret_buffer + 1, 8, 1000);
	UARTDisplayReturn ret;
	u8 * ret_buffer = (u8 *) &ret;
	ret_buffer[0] = display_ret_buffer[0];
	// Retrieve remaining header
	HAL_StatusTypeDef hal_uart_ret = HAL_UART_Receive(display_uart, ret_buffer + 1, sizeof(UARTDisplayCmdHeader) -1, 1000);
	if(hal_uart_ret!=HAL_OK) return;

	UART_Display_Normalize_Cmd(&ret.header); // Reverse byte indent

	u8 ret_length = ret.header.length - 3;

	if(ret_length>0)
		hal_uart_ret = HAL_UART_Receive(display_uart, (u8 *) &ret.body, ret_length, 1000);
	// Reverse word in data
	// u16 * data = (u16 *) ret.body.data;
	if(hal_uart_ret==HAL_OK){
//		printf("ReadCallback:\r\n  Address=%04x\r\n  CmdLen=%d\r\n  BodyLen=%d\r\n  body=",
//				ret.header.address,
//				ret.header.length,
//				ret.body.len);
//		for(int i=0;i<ret.body.len;i++) {
//			printf("%04x ", data[i]);
//		}
//		printf("\r\n");
	}
	if(display_requested == 0) // Unexpected transmit, may be the touch data auto upload
	{
		UART_Display_HandleTouch(&ret);
	}
	display_requested = 0;
	UART_Display_Receive_IT(huart);
	return;
}



void UART_Display_Reset(void)
{
	u8 reset_cmd[] = {0x55, 0xaa, 0x5a, 0xa5};
	u8 read_buffer[4];
	u8 attempt = 10;
	DISPLAY_StatusTypeDef ret;
	if((ret = UART_Display_Write(DISPLAY_ADDR_RESET, 4, reset_cmd))!=DISPLAY_OK){
		printf("UART Display timeout (code=%d)\r\n", ret);
		return;
	}
	UART_Display_Receive();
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

	//HAL_UART_Receive_IT(display_uart,(u8 *) display_ret_buffer, 1);
	UART_Display_Receive_IT(display_uart);
}


DISPLAY_StatusTypeDef UART_Display_SendCmd(u16 addr, u8 opt, u8 length, u8 * data)
{
	UARTDisplayCmd * cmd = &display_cmd;
	if (length > 249) return 0;
	cmd->header.length = 1 + 2 + length;
	cmd->header.opt = opt;
	cmd->header.address = addr>>8 | addr<<8;
	memcpy(&cmd->data, data, length);
	HAL_StatusTypeDef ret = HAL_UART_Transmit(display_uart, (u8 *) cmd, length + sizeof(UARTDisplayCmdHeader), DISPLAY_UART_TIMEOUT);
	if(ret==HAL_ERROR) 		return DISPLAY_ERROR;
	if(ret==HAL_TIMEOUT) 	return DISPLAY_WRITE_TIMEOUT;
	if(ret==HAL_BUSY)		return DISPLAY_INTERFACE_BUSY;
	return DISPLAY_WRITE_OK;
}

void UART_Display_Normalize_Cmd(UARTDisplayCmdHeader *header)
{
	header->address = (header->address)>>8 | (header->address)<<8;
}

DISPLAY_StatusTypeDef UART_Display_Receive(void)
{
	UARTDisplayCmdHeader * cmd_header = &display_cmd.header;
	HAL_StatusTypeDef ret = HAL_UART_Receive(display_uart, (u8 *) cmd_header, sizeof(UARTDisplayCmdHeader), DISPLAY_UART_TIMEOUT);
	if(ret==HAL_OK){
		UART_Display_Normalize_Cmd(cmd_header);
		u8 ret_length = cmd_header->length - 3;
		if(ret_length>0)
			ret = HAL_UART_Receive(display_uart, display_cmd.data, ret_length, DISPLAY_UART_TIMEOUT);

	}
	if(ret==HAL_ERROR) 		return DISPLAY_ERROR;
	if(ret==HAL_TIMEOUT) 	return DISPLAY_TIMEOUT;
	if(ret==HAL_BUSY)		return DISPLAY_INTERFACE_BUSY;
	return DISPLAY_OK;
}

void UART_Display_Receive_IT(UART_HandleTypeDef *huart)
{
	HAL_UART_Receive_IT(huart,(u8 *) display_ret_buffer, 1);
}

DISPLAY_StatusTypeDef UART_Display_Write(u16 addr, u16 length, u8 *data)
{
	DISPLAY_StatusTypeDef ret;
	u8 section_length;
	u8 end = 1;
	u16 addr_delta;

	HAL_UART_AbortReceive(display_uart);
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

		addr_delta = (section_length>>1);
		addr += addr_delta;

		data += addr_delta<<1;
	}
	UART_Display_Receive_IT(display_uart);
	return ret;
}

short UART_Display_Read(u16 addr, u8 length, u8 *data)
{
	HAL_UART_AbortReceive(display_uart);
	if(length > 0x7c) return 0;
	UART_Display_SendCmd(addr, DISPLAY_READ_CMD, 1, &length);
	if(UART_Display_Receive()){
		u8 read_length = display_cmd.data[0];
		if(read_length>0) {
			memcpy(data, display_cmd.data + 1, read_length*2);
		}
		return read_length*2;
	}
	UART_Display_Receive_IT(display_uart);
	return -1;
}

void UART_Display_Read_IT(u16 addr, u8 length)
{
	display_requested = 1;
	UART_Display_SendCmd(addr, DISPLAY_READ_CMD, 1, &length);
}

