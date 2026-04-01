#include "uart_display.h"

#define UI_CHART_START_X 30
#define UI_CHART_START_Y 30
#define UI_CHART_WIDTH 440
#define UI_CHART_HEIGHT 440

#define UI_CHART_LINE_COLOR_RED 0xf800
#define UI_CHART_LINE_COLOR_BLUE 0x00ff
#define UI_CHART_LINE_COLOR UI_CHART_LINE_COLOR_RED

#define UI_CHART_N 100

#define UI_PAGE_SETTING 0
#define UI_PAGE_MEASURE 4

#ifdef _UI_LIB
#else
#define _UI_LIB


typedef struct {
	u16 x;
	u16 y;
} Point;

typedef struct {
	u16 type;
	u16 n;
	u16 color;
	Point points[UI_CHART_N];
	u16 end;
} Line;

typedef struct {
	u16 x;
	u16 y;
} VarIcon;

void UI_Init(void);
void UI_Test(void);

void UI_draw_global_line(void);
void UI_SetVarIconPosition(u16 addr, u16 x, u16 y);
void UI_DrawLine(u16 addr, Line* line);
u32 UART_Display(u16 address);

void UI_GoPage(u16 id);
void UI_SetText(u16 addr, char * text);
void UI_Write_DWORD(u16 address, u32 data);
u32 UI_Read_DWORD(u16 address);

u16 UI_Read_WORD(u16 address);
void UI_Write_WORD(u16 address, u16 data);

void UI_Write_f32(u16 address, float data);
#endif
