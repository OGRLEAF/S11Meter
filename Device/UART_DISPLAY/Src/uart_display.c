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

UARTDisplaySysConfig display_sys_config;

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

	if(hal_uart_ret==HAL_OK){

	}

	UART_Display_DisableVarAutoUpload();

	if(display_requested == 0) // Unexpected transmit, may be the touch data auto upload
	{
		UART_Display_HandleTouch(&ret);
	}
	display_requested = 0;
	UART_Display_Receive_IT(huart);

	UART_Display_EnableVarAutoUpload();
	return;
}



void UART_Display_Reset(void)
{
	u8 reset_cmd[] = {0x55, 0xaa, 0x5a, 0xa5};

	DISPLAY_StatusTypeDef ret;
	if((ret = UART_Display_Write(DISPLAY_ADDR_RESET, 4, reset_cmd))!=DISPLAY_OK){
		printf("UART Display timeout (code=%d)\r\n", ret);
		return;
	}
	UART_Display_Receive();
	delay_ms(1000);
	UART_Display_ReadConfig(&display_sys_config);

//	display_sys_config.orient = DISPLAY_ORIENT_180;
	display_sys_config.touch_sound = 0;
	UART_Display_WriteConfig(&display_sys_config);
	UART_Display_Receive_IT(display_uart);
}


void UART_Display_DisableVarAutoUpload(void)
{
	display_sys_config.var_auto_upload = 0;
	UART_Display_WriteConfig(&display_sys_config);
}

void UART_Display_EnableVarAutoUpload(void)
{
	display_sys_config.var_auto_upload = 1;
	UART_Display_WriteConfig(&display_sys_config);
}

void UART_Display_ReadConfig(UARTDisplaySysConfig * sys_config)
{
	u32 config_dword;
	u8 * config = (u8 *) &config_dword;
	config_dword = UART_Display_Read_DWORD(DISPLAY_ADDR_SYSCONFIG);
	printf("config=%x\r\n", *config);
	sys_config->crc = (*config) >> 7;
	sys_config->load_22 = ((*config) >> 5) & 0b1;
	sys_config->var_auto_upload = ((*config) >> 4) & 0b1;
	sys_config->touch_sound = ((*config) >> 3) & 0b1;
	sys_config->backlight = ((*config) >> 2) & 0b1;
	sys_config->orient = (*config) & 0b11;

	printf("crc=%d, load_22=%d, var_auto_upload=%d, touch_sound=%d, backlight=%d, orient=%d\r\n",
			sys_config->crc,
			sys_config->load_22,
			sys_config->var_auto_upload,
			sys_config->touch_sound,
			sys_config->backlight,
			sys_config->orient);
}

void UART_Display_WriteConfig(UARTDisplaySysConfig * sys_config)
{
	u32 config_dword = 0;
	config_dword |= sys_config->crc;
	config_dword <<= 2;
	config_dword |= sys_config->load_22;
	config_dword <<= 1;
	config_dword |= sys_config->var_auto_upload;
	config_dword <<= 1;
	config_dword |= sys_config->touch_sound;
	config_dword <<= 1;
	config_dword |= sys_config->backlight;
	config_dword <<= 2;
	config_dword |= sys_config->orient;
	config_dword |= 0x5a000000;
	UART_Display_Write_DWORD(DISPLAY_ADDR_SYSCONFIG, config_dword);
}


void UART_Display_SetPic(u16 pic_id)
{
	UART_Display_Write_DWORD(DISPLAY_ADDR_PICSET, pic_id | 0x5a010000);
}

void UART_Display_Write_DWORD(u16 address, u32 data)
{
	u8 *reversed_data = (u8 *) &data;
	data = reversed_data[0]<<24 | reversed_data[1]<<16 | reversed_data[2]<<8 | reversed_data[3];
	UART_Display_Write(address, sizeof(u32), (u8 *) &data);
}

u32 UART_Display_Read_DWORD(u16 address)
{
	u8 ret[4];
	u32 ret_v;
	if(UART_Display_Read(address, sizeof(u32), ret)>=0){
		ret_v = (ret[0]<<24 | ret[1]<<16 | ret[2]<<8 | ret[3]);
		return ret_v;
	}
	return -1;
}

void UART_Display_Write_WORD(u16 address, u16 data)
{
	data = DISPLAY_U16_REVERSED(data);
	UART_Display_Write(address, sizeof(u16), (u8 *) &data);
}


u16 UART_Display_Read_WORD(u16 address)
{
	u8 ret[2];
	u16 ret_v;
	if(UART_Display_Read(address, sizeof(u16), ret)>=0){
		ret_v = (ret[0]<<8 | ret[1]);
		return ret_v;
	}
	return -1;
}

void UART_Display_Write_Text(u16 address, char * text, u16 length)
{

//	printf("text=%s, len=%d, address=%x", text, length, address);
    if(length%2)
    {
    	u8 terminate[] = {0x30, 0xff, 0xff, text[length-1]};
    	UART_Display_Write(address, length, (u8 *) text);
    	UART_Display_Write_DWORD(address + (length>>1), *((u32 *) terminate));
    }
    else
    {
    	UART_Display_Write(address, length, (u8 *) text);
    	UART_Display_Write_WORD(address + (length>>1), 0xffff);
    }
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
	//printf("[UART_Display_Receive]RET=%d\r\n", ret);
	if(ret==HAL_ERROR) 		return DISPLAY_ERROR;
	if(ret==HAL_TIMEOUT) 	return DISPLAY_TIMEOUT;
	if(ret==HAL_BUSY)		return DISPLAY_INTERFACE_BUSY;
	return DISPLAY_OK;
}

void UART_Display_Receive_IT(UART_HandleTypeDef *huart)
{
	HAL_UART_Receive_IT(huart,(u8 *) display_ret_buffer, 1);
}

u16 addr_record[100];
DISPLAY_StatusTypeDef UART_Display_Write(u16 addr, u16 length, u8 *data)
{
	DISPLAY_StatusTypeDef ret = DISPLAY_WRITE_OK;
	u8 section_length;
	u8 end = 1;
	u16 addr_delta;
	u32 index = 0;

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
		addr_record[index++] = addr;
		addr_record[index++] = display_cmd.header.address;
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
	if(UART_Display_Receive()==DISPLAY_OK){
		u8 read_length = display_cmd.data[0];
//		printf("[UART_Display_Read]Read length=%d\r\n", read_length);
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

