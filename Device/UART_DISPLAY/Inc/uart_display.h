#include "uart.h"
#include "sys.h"
#include <string.h>

#define DISPLAY_ADDR_RESET 0x04
#define DISPLAY_ADDR_SYSCONFIG 0x80
#define DISPLAY_ADDR_PICSET	0x84
#define DISPLAY_WRITE_CMD 0x82
#define DISPLAY_READ_CMD 0x83
#define DISPLAY_MAX_DATA_LENGTH 249

#define DISPLAY_DEFINED_KEYS 6
#define DISPLAY_MAX_KEY_VALUE (DISPLAY_DEFINED_KEYS-1)

#define DISPLAY_U16_REVERSED(x) (u16)((x)>>8 | (x) << 8)

#define DISPLAY_UART_TIMEOUT 1000

typedef enum
{
  DISPLAY_OK   	   = 0x00U,
  DISPLAY_ERROR    = 0x01U,
  DISPLAY_INTERFACE_BUSY     = 0x02U,
  DISPLAY_TIMEOUT  = 0x03U,
  DISPLAY_DEVICE_BUSY = 0x04U,
  DISPLAY_READ_TIMEOUT,
  DISPLAY_WRITE_TIMEOUT,
  DISPLAY_WRITE_OK,
} DISPLAY_StatusTypeDef;

typedef enum _data_type_enum {DATA_CHAR=1, DATA_WORD=2, DATA_DWORD=4} DataType;


#define DISPLAY_ORIENT_0	0b00
#define DISPLAY_ORIENT_90	0b01
#define DISPLAY_ORIENT_180	0b10
#define DISPLAY_ORIENT_270	0b11

#define DISPLAY_CONFIG_CRC   0b0

typedef struct _display_system_config_struct {
	u8 crc;
	u8 load_22;
	u8 var_auto_upload;
	u8 touch_sound;
	u8 backlight;
	u8 orient;
} UARTDisplaySysConfig;

typedef struct _display_cmd_header_struct {
	u8 header[2];
	u8 length;
	u8 opt;
	u16 address;
} UARTDisplayCmdHeader;

typedef struct _display_touch_struct {
	u8 header[2];
	u8 length;
	u8 opt;
	u16 address;
	u8 data_size;
} UARTDisplayTouchReturn;
//typedef UARTDisplayReturn UARTDisplayTouchReturn;

typedef struct _display_write_cmd_struct {
	UARTDisplayCmdHeader header;
	u8 data[249];
} UARTDisplayCmd;

typedef struct _display_return_body_struct {
	u8 len;
	u8 data[249];
} UARTDisplayReturnBody;

typedef struct _display_return_struct {
	UARTDisplayCmdHeader header;
	UARTDisplayReturnBody body;
} UARTDisplayReturn;

typedef void(*UARTDisplayTouchCallback)(UARTDisplayReturn * touch_ret);

typedef struct _display_touch_map_struct {
	u16 address;
	UARTDisplayTouchCallback callback;
	void * var_p;
	DataType data_type;
} UARTDisplayTouchMap;

void UART_Display_Init();
void UART_Display_Reset();
void UART_Display_EnableVarAutoUpload(void);
void UART_Display_DisableVarAutoUpload(void);
void UART_Display_ReadConfig(UARTDisplaySysConfig * sys_config);
void UART_Display_WriteConfig(UARTDisplaySysConfig * sys_config);

void UART_Display_SetPic(u16 pic_id);
void UART_Display_Write_DWORD(u16 address, u32 data);
u32 UART_Display_Read_DWORD(u16 address);
void UART_Display_Write_WORD(u16 address, u16 data);
u16 UART_Display_Read_WORD(u16 address);

void UART_Display_Write_Text(u16 address, char * text, u16 length);

u8 UART_Display_SendCmd(u16 addr, u8 opt, u8 length, u8 * data);
u8 UART_Display_Receive(void);
u8 UART_Display_Write(u16 addr, u16 length, u8 *data);


short UART_Display_Read(u16 addr, u8 length, u8 *data);
void UART_Display_SetTouchCallback(UARTDisplayTouchMap *touch);
// TODO
// void UART_Display_SetTouchCallback(UARTDisplayTouchMap *touch, TYPE(WORD, DWORD, CHARS...));
