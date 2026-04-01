#include "meter.h"
//#include "uart_display.h"
#include "ui.h"

#define METER_UI_FREQ_START_ADDR	0x2000
#define METER_UI_FREQ_CENTER_ADDR	0x2004
#define METER_UI_FREQ_END_ADDR		0x2008

#define METER_UI_FREQ_STEP_ADDR		METER_UI_FREQ_CENTER_ADDR

#define METER_UI_CURSOR_ADDR		0x2536

#define METER_UI_SMITH_ADDR			0x1000
#define METER_UI_AMPLI_ADDR			0x2036

#define METER_UI_CUROSR_FREQ_ADDR	0x2558
#define METER_UI_ZREAL_ADDR			0x2562
#define METER_UI_ZIMAG_ADDR			0x2566
#define METER_UI_GREAL_ADDR			0x2570
#define METER_UI_GIMAG_ADDR			0x2574
#define METER_UI_VSWR_ADDR			0x2578
#define METER_UI_RL_ADDR			0x2582
#define METER_UI_PHI_ADDR			0x2586
#define METER_UI_DEG_ADDR			0x2590
#define METER_UI_RUNLOOP_ADDR		0x2594
#define METER_UI_UNIT_ADDR			0x2732
#define METER_UI_TARGET_ADDR		0x2728
#define METER_UI_IFSWEEP_ADDR		0x2726

#define METER_UI_UNIT_HZ			0
#define METER_UI_UNIT_KHZ			1
#define METER_UI_UNIT_MHZ			2

#define METER_UI_DOSWEEP			1
#define METER_UI_NOSWEEP			0

#define METER_UI_MSG_ADDR			0x2594

#define METER_UI_KEY_CALIBRATE 		0x0001
#define METER_UI_KEY_RUN_SWEEP		0x0000
#define METER_UI_KEY_SETCENTER		0x0002


void Meter_UI_Init(void);
int Meter_UI_RunSingle(void);
void Meter_UI_UpdateSweepSetting(void);
void Meter_UI_SetUnit(u8 unit);
int Meter_UI_RunSweep(void);
