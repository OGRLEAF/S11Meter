#include "sys.h"
#include "uart.h"

#define Begin() static int state=0; switch(state){ case 0:
#define Yield(x) do { state=__LINE__; return x; case __LINE__:;} while(0)
#define End() }

#define CMD_STATE_IDLE 0x00
#define CMD_STATE_BEGIN 0x01
#define CMD_STATE_END 0x02

#define CMD_ACK 0x00
#define CMD_ERR 0x01

#define CMD_LIST_LENGTH 10

#define CMD_CH_CANCEL 0x03
typedef int (*cmd_callback)(int argc, char **args);

typedef u8 Cmd_State;
typedef struct {
	const char * name;
	const char * format;
	u8 enable;
	u8 id;
	cmd_callback callback;
} cmd_type;

typedef struct {
	char *args[10];
	int argc;
	char * name;
} cmd_body;

void cmd_init(UART_HandleTypeDef * uart);
void cmd_enable_dma_write(DMA_HandleTypeDef * hdma_usart1_tx);
Cmd_State receive_cmd(void);
void receive_cmd_dma(void);
int cmd_get_matched(char * name);
int cmd_invoke(char *cmd, int argc, char **args);
int cmd_register(const char * name, const char * format, cmd_callback callback);
u8 cmd_dma_write_wait(void);
void cmd_direct_write(u8 * buf, u16 size);
void cmd_binary_transmit(u8 *buf, u16 size);
