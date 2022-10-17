#include "meter_ui.h"
#include "stdio.h"
#include "arm_math.h"

SweepSetting ui_sweep_setting;
extern SweepSetting sweep_setting;

SampleData history_value[METER_MAX_SAMPLE_N];

UARTDisplayTouchMap single_btn_touch;
UARTDisplayTouchMap start_freq_update, center_freq_update, end_freq_update, drag_adj_update;
Line global_line;
Line amplitude_line;
u16 key_value = 0xffff;
u32 cursor_value = 0;

// Defined touch handle functions
void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret);
void Meter_UI_UpdateUIFrequencyVar(void);
void Meter_UI_onKeysTouched(UARTDisplayReturn * touch_ret);
void Meter_UI_onCursorUpdated(UARTDisplayReturn * touch_ret);


int Meter_UI_RunSweep(void);


void Meter_UI_Init(void)
{
	UART_Display_Init();
	UART_Display_Reset();


	for(int i=0;i<UI_CHART_N;i++){
		global_line.points[i].x = i*4;
		global_line.points[i].y = i*i/25;
	}
	global_line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR_RED);
	amplitude_line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR_BLUE);
	UI_DrawLine(0x1000, &global_line);
	UI_DrawLine(0x2036, &amplitude_line);
	UI_SetVarIconPosition(0x5000, 100, 100);

	single_btn_touch.address = 0x0000;
	single_btn_touch.var_p = &key_value;
	single_btn_touch.callback = Meter_UI_onKeysTouched;
	single_btn_touch.data_type = DATA_WORD;
	UART_Display_SetTouchCallback(&single_btn_touch);

	start_freq_update.address = METER_UI_FREQ_START_ADDR;
	start_freq_update.callback = Meter_UI_onFreqChange;
	start_freq_update.data_type = DATA_DWORD;
	start_freq_update.var_p = &ui_sweep_setting.start;
	UART_Display_SetTouchCallback(&start_freq_update);

	center_freq_update.address = METER_UI_FREQ_CENTER_ADDR;
	center_freq_update.callback = NULL;
	center_freq_update.data_type = DATA_DWORD;
	center_freq_update.var_p = &ui_sweep_setting.center;
	UART_Display_SetTouchCallback(&center_freq_update);

	end_freq_update.address = METER_UI_FREQ_END_ADDR;
	end_freq_update.callback = Meter_UI_onFreqChange;
	end_freq_update.data_type = DATA_DWORD;
	end_freq_update.var_p = &ui_sweep_setting.end;
	UART_Display_SetTouchCallback(&end_freq_update);


	drag_adj_update.address = METER_UI_CURSOR_ADDR;
	drag_adj_update.callback = Meter_UI_onCursorUpdated;
	drag_adj_update.data_type = DATA_WORD;
	drag_adj_update.var_p = &cursor_value;
	UART_Display_SetTouchCallback(&drag_adj_update);

	ui_sweep_setting = sweep_setting;

	Meter_UI_UpdateUIFrequencyVar();
}


void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret)
{
	if(ui_sweep_setting.start < ui_sweep_setting.end)
	{
		ui_sweep_setting.center = (ui_sweep_setting.start + ui_sweep_setting.end)>>1;
		ui_sweep_setting.mode = SWEEP;
		sweep_setting = ui_sweep_setting;
	}
	else if(ui_sweep_setting.start == ui_sweep_setting.end)
	{
		ui_sweep_setting.center = ui_sweep_setting.start;
		ui_sweep_setting.mode = SINGLE;
		sweep_setting = ui_sweep_setting;
	}
	else
	{
	}
	Meter_UI_UpdateUIFrequencyVar();
}

void Meter_UI_UpdateUIFrequencyVar(void)
{
	UI_Write_DWORD(METER_UI_FREQ_START_ADDR, sweep_setting.start);
	UI_Write_DWORD(METER_UI_FREQ_CENTER_ADDR, sweep_setting.center);
	UI_Write_DWORD(METER_UI_FREQ_END_ADDR, sweep_setting.end);
}

void Meter_UI_onKeysTouched(UARTDisplayReturn * touch_ret)
{
	if(key_value==METER_UI_KEY_RUN_SWEEP) {
		switch(sweep_setting.mode) {
		case SWEEP:
			Meter_UI_RunSweep();
			break;
		case SINGLE:
			Meter_UI_RunSingle();
			break;
		}

	}
}


void Meter_UI_onCursorUpdated(UARTDisplayReturn * touch_ret)
{
//	Point point = Meter_UI_PositionMap(&sample_data.gamma);
//	meter_print_value(&sample_data);
	UI_SetVarIconPosition(0x5000, global_line.points[cursor_value].x - 8,
								  global_line.points[cursor_value].y - 8);
	UI_SetVarIconPosition(0x5036, amplitude_line.points[cursor_value].x - 8,
						   	   	  amplitude_line.points[cursor_value].y - 8);
	SampleData * meter_value = &history_value[cursor_value];
	meter_print_value(meter_value);
}

Point Meter_UI_PositionMap(ComplexData *gamma)
{
	Point point;
	if(gamma->real<-1) {
		gamma->real = -1;
	}else if(gamma->real>1) {
		gamma->real = 1;
	}
	if(gamma->imag<-1) {
		gamma->imag = -1;
	}else if(gamma->imag>1) {
		gamma->imag = 1;
	}

	point.x = gamma->real * 220 + 220;
	point.y = gamma->imag * 220 + 220;
	return point;
}

Point Meter_UI_AmplitudeMap(u16 index, ComplexData * value)
{
	Point point;
	float step = 440.0/UI_CHART_N;
	double amp = sqrt(value->real*value->real + value->imag*value->imag);
	point.x = step*index;
	point.y = (1-amp) * 440;
	return point;
}

int display_index = 0;
u8 Meter_UI_SweepPointHandler(SampleData * sample_data_p)
{
	global_line.points[display_index] = Meter_UI_PositionMap(&sample_data_p->gamma);
	amplitude_line.points[display_index] = Meter_UI_AmplitudeMap(display_index, &sample_data_p->gamma);
	history_value[display_index] = *sample_data_p;
	display_index += 1;
	return 0;
}

int Meter_UI_RunSweep(void)
{
	display_index = 0;
	if(meter_sweep_general(Meter_UI_SweepPointHandler)) {
		UI_SetVarIconPosition(0x5000, global_line.points[0].x - 8, global_line.points[0].y - 8);
		UI_SetVarIconPosition(0x5036, amplitude_line.points[0].x - 8, amplitude_line.points[0].y - 8);
		UI_DrawLine(0x1000, &global_line);
		UI_DrawLine(0x2036, &amplitude_line);
	}

	return 0;
}

int Meter_UI_RunSingle(void)
{
	SampleData sample_data = meter_single_point();
	Point point = Meter_UI_PositionMap(&sample_data.gamma);
	meter_print_value(&sample_data);
	UI_SetVarIconPosition(0x5000, point.x - 8, point.y - 8);
	return 0;
}

