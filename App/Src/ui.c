#include "ui.h"

Line global_line;

void UI_Init(void)
{
	UART_Display_Init();
	UART_Display_Reset();
}

void UI_Test(void)
{
	u16 draw_line[] = {0x0002, 0x0004, 0xF800, 0x003c, 0x001e, 0x01f4, 0x00fa, 0x0118, 0x00fa, 0x00FC, 0x0168, 0x015E, 0x0168, 0x015E, 0x0136, 0xFF00};
	for(int i=0;i<sizeof(draw_line);i++)
	{
		draw_line[i] = draw_line[i]<<8 | draw_line[i]>>8;
	}
	UART_Display_Write(0x1000, sizeof(draw_line), (u8*) draw_line);
}

void UI_draw_global_line(void)
{
	global_line.type = DISPLAY_U16_REVERSED(0x0002);
	global_line.n = DISPLAY_U16_REVERSED(UI_CHART_N);
	global_line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR);

	for(int i=0;i<UI_CHART_N;i++)
	{
		global_line.points[i].x = DISPLAY_U16_REVERSED(global_line.points[i].x + UI_CHART_START_X + 1);
		global_line.points[i].y = DISPLAY_U16_REVERSED(global_line.points[i].y + UI_CHART_START_Y + 1);
	}
	global_line.end = DISPLAY_U16_REVERSED(0xff00);
	UART_Display_Write(0x1000, sizeof(Line), (u8 *) &global_line);
}


/*
void UI_draw_line(u16 *x, u16 *y, u16 n)
{


	line.type = DISPLAY_U16_REVERSED(0x0002);
	line.n = DISPLAY_U16_REVERSED(n - 1);
	line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR);

	for(int i=0;i<n;i++)
	{
		line.points[i].x = DISPLAY_U16_REVERSED(x[i] + UI_CHART_START_X + 1);
		line.points[i].y = DISPLAY_U16_REVERSED(y[i] + UI_CHART_START_Y + 1);
	}
	line.end = DISPLAY_U16_REVERSED(0xff00);
	UART_Display_Write(0x1000, sizeof(line), (u8 *) &line);
}
*/
