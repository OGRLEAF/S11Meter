#include "uart.h"
#include "sys.h"
#include <string.h>

#define DISPLAY_ADDR_RESET 0x04
#define DISPLAY_ADDR_CONFIG 0x80
#define DISPLAY_WRITE_CMD 0x82
#define DISPLAY_READ_CMD 0x83
#define DISPLAY_MAX_DATA_LENGTH 249

#define DISPLAY_DEFINED_KEYS 4
#define DISPLAY_MAX_KEY_VALUE (DISPLAY_DEFINED_KEYS-1)

#define DISPLAY_U16_REVERSED(x) (u16)((x)>>8 | (x) << 8)

typedef struct _display_cmd_header_struct {
	u8 header[2];
	u8 length;
	u8 opt;
	u16 address;
} UARTDisplayCmdHeader;

typedef struct _display_touch_return_struct {
	u8 header[2];
	u8 length;
	u8 opt;
	u16 address;
	u8 data_size;
} UARTDisplayTouchReturn;

typedef struct _display_write_cmd_struct {
	UARTDisplayCmdHeader header;
	u8 data[249];
} UARTDisplayCmd;

typedef void(*UARTDisplayTouchCallback)(u16 key);

typedef struct _display_touch_map_struct {
	u16 address;
	UARTDisplayTouchCallback callback;
} UARTDisplayTouchMap;



void UART_Display_Init();
void UART_Display_Reset();
u8 UART_Display_SendCmd(u16 addr, u8 opt, u8 length, u8 * data);
u8 UART_Display_Receive(void);
u8 UART_Display_Write(u16 addr, u16 length, u8 *data);
short UART_Display_Read(u16 addr, u8 length, u8 *data);
void UART_Display_SetTouchCallback(u16 addr, UARTDisplayTouchCallback callback);
