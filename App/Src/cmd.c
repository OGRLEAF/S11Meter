#include "cmd.h"
#include "led.h"
#include "string.h"
#include "stdio.h"

UART_HandleTypeDef * cmd_uart;
DMA_HandleTypeDef * cmd_hdma_usart1_tx;
u8 rx_buf[128];
cmd_type cmd_list[CMD_LIST_LENGTH];
u8 cmd_id_gen = 0;
u8 enable_dma_write = 0;

void receive_cmd_dma_callback(UART_HandleTypeDef *uart);
int _cmd_main(int argc, char **args);

void cmd_init(UART_HandleTypeDef * uart)
{
	cmd_uart = uart;
	useRxListener(receive_cmd_dma_callback);
	cmd_register("NanoVNA", "format", _cmd_main);
	//cmd_register("\0", "format", _cmd_main);
}

void cmd_enable_dma_write(DMA_HandleTypeDef * hdma_usart1_tx)
{
	cmd_hdma_usart1_tx = hdma_usart1_tx;
	enable_dma_write = 1;

}

Cmd_State receive_cmd(void)
{
	u8 *rx_buf_start = rx_buf;
	memset(rx_buf_start, 0x00, 128);
	LED_ON;
	HAL_UART_Receive(cmd_uart,(u8 *) rx_buf_start, 3, HAL_MAX_DELAY);
	LED_OFF;
	if(strcmp((char *)rx_buf_start, "CMD")==0){
		return CMD_ACK;
	}else {
		return CMD_ERR;
	}
}

void receive_cmd_dma(void)
{
	u8 *rx_buf_start = rx_buf;
	memset(rx_buf_start, 0x00, 128);
	LED_OFF;
	cmd_dma_write_wait();
	printf("> ");
	HAL_UART_Receive_IT(cmd_uart,(u8 *) rx_buf_start, 1);
}


void receive_cmd_dma_callback(UART_HandleTypeDef *uart)
{
	cmd_body cmd;
	char cmd_buf[64];
	char *p = cmd_buf;
	char drop;
	LED_ON;
	memset(cmd_buf, 0, 64);
	*p = rx_buf[0];
	cmd.name = p;
	cmd.argc = 0;
	while(1){
		if(*p=='\n' || *p =='\r'){
			*p = '\0';
			break;
		}
		p++;
		if(HAL_UART_Receive(cmd_uart,(u8 *) p, 1, HAL_MAX_DELAY)==HAL_OK){
		}else return;
	}

//	printf("\r\n%s %d, %d\r\n", cmd_buf, strlen(cmd.name), cmd_buf[0]);
	int cmd_str_len = strlen(cmd_buf);
	for(int i=0; i<cmd_str_len;i++)
	{
		if(cmd_buf[i]==' '){
			cmd_buf[i] = '\0';	// split string by space
			cmd.args[cmd.argc] = cmd_buf + i + 1; // select as arg
			cmd.argc++;
		}
	}
	cmd_invoke(cmd.name, cmd.argc, cmd.args);
	HAL_UART_Receive(cmd_uart,(u8 *) &drop, 1, HAL_MAX_DELAY);
	receive_cmd_dma();
	LED_OFF;
}

int cmd_register(const char * name, const char * format, cmd_callback callback)
{
	int i = cmd_id_gen;
	if(i>=CMD_LIST_LENGTH) return -1;
	cmd_list[i].name = name;
	cmd_list[i].format = format;
	cmd_list[i].id = i;
	cmd_list[i].callback = callback;
	cmd_id_gen ++;
	printf("CMD add: %s\r\n", name);
	return i;
}

int cmd_get_matched(char * name)
{

	for(int i=0;i<cmd_id_gen;i++)
	{
//		printf("cmp: %s %s, len %d %d\r\n", cmd_list[i].name, name, strlen(cmd_list[i].name), strlen(name));
		if(strcmp(cmd_list[i].name, name)==0){
//			printf("OK\r\n");
			return i;
		}
	}
	return -1;
}

int cmd_invoke(char *cmd, int argc, char **args)
{
	int cmd_id = -1;
	cmd_id = cmd_get_matched(cmd);
	printf("\r\n");
	if(cmd_id==-1){
		printf("Command not found\r\n");
		return -1;
	}
	cmd_list[cmd_id].callback(argc, args);
	return 0;
}

u8 cmd_uart_dma_status = 0;
u8 cmd_dma_write_wait(void)
{
	if(cmd_uart_dma_status){
		while(1) { // wait for previous dma transmit
			if(__HAL_DMA_GET_FLAG(cmd_hdma_usart1_tx, DMA_FLAG_TC4)){
				__HAL_DMA_CLEAR_FLAG(cmd_hdma_usart1_tx, DMA_FLAG_TC4);
				HAL_UART_DMAStop(cmd_uart);
				cmd_uart_dma_status = 0;
				break;
			}
		}
	}
	return 1;
}

void cmd_direct_write(u8 * buf, u16 size)
{
	if(enable_dma_write){
		cmd_dma_write_wait();
		HAL_UART_Transmit_DMA(cmd_uart, (u8 *) buf, size);
		cmd_uart_dma_status = 1;
	}
}

void cmd_binary_transmit(u8 *buf, u16 size)
{
	HAL_UART_Transmit(cmd_uart, buf, size, 1000);
}


void cmd_open_raw_write(void)
{

}

int _cmd_main(int argc, char **args)
{
	return 0;
}

