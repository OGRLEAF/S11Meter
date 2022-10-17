#include "meter.h"
//#include "uart_display.h"
#include "ui.h"

#define METER_UI_FREQ_START_ADDR	0x2000
#define METER_UI_FREQ_CENTER_ADDR	0x2004
#define METER_UI_FREQ_END_ADDR		0x2008
#define METER_UI_CURSOR_ADDR		0x2536
#define METER_UI_KEY_RUN_SWEEP	0x0000


void Meter_UI_Init(void);
int Meter_UI_RunSingle(void);
