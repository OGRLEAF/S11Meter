#include "meter_ui.h"
#include "stdio.h"
#include "string.h"
#include "arm_math.h"

SweepSetting ui_sweep_setting;
extern SweepSetting sweep_setting;

SampleData history_value[METER_MAX_SAMPLE_N];

UARTDisplayTouchMap single_btn_touch;
UARTDisplayTouchMap start_freq_update, center_freq_update, step_freq_update, end_freq_update, drag_adj_update;
Line global_line;
Line amplitude_line;
u16 key_value = 0xffff;
u32 cursor_value = 0;
int display_index = 0;
u8 meter_loop = 0;
u32 ui_unit_factor = 1e3;

char welcome_text[] = "Welcome.";

// Defined touch handle functions
void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret);
void Meter_UI_onCenterFreqChange(UARTDisplayReturn * touch_ret);
void Meter_UI_UpdateUIFrequencyVar(void);
void Meter_UI_onKeysTouched(UARTDisplayReturn * touch_ret);
void Meter_UI_onCursorUpdated(UARTDisplayReturn * touch_ret);



void Meter_UI_CaculateParams(SampleData * sample_data);

void Meter_UI_Init(void)
{
	UI_Init();

	UI_GoPage(UI_PAGE_MEASURE);
	UI_SetText(METER_UI_MSG_ADDR, welcome_text);


	global_line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR_RED);
	amplitude_line.color = DISPLAY_U16_REVERSED(UI_CHART_LINE_COLOR_BLUE);
	UI_DrawLine(METER_UI_SMITH_ADDR, &global_line);
	UI_DrawLine(METER_UI_AMPLI_ADDR, &amplitude_line);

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

	center_freq_update.address = METER_UI_TARGET_ADDR;
	center_freq_update.callback = Meter_UI_onCenterFreqChange;
	center_freq_update.data_type = DATA_DWORD;
	center_freq_update.var_p = &ui_sweep_setting.center;
	UART_Display_SetTouchCallback(&center_freq_update);

	step_freq_update.address = METER_UI_FREQ_STEP_ADDR;
	step_freq_update.callback = Meter_UI_onFreqChange;
	step_freq_update.data_type = DATA_DWORD;
	step_freq_update.var_p = &ui_sweep_setting.step;
	UART_Display_SetTouchCallback(&step_freq_update);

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
	UI_Write_DWORD(METER_UI_CUROSR_FREQ_ADDR, ui_sweep_setting.start);
	Meter_UI_SetUnit(METER_UI_UNIT_KHZ);
}


void Meter_UI_SetUnit(u8 unit)
{
	switch(unit) {
	case METER_UI_UNIT_KHZ:
		ui_unit_factor = 1000;
		break;
	case METER_UI_UNIT_HZ:
		ui_unit_factor = 1;
		break;
	case METER_UI_UNIT_MHZ:
		ui_unit_factor = 1e6;
	default:
		return;
	}
	ui_sweep_setting.start = ui_sweep_setting.start / ui_unit_factor;
	ui_sweep_setting.end = ui_sweep_setting.end / ui_unit_factor;
	ui_sweep_setting.center = ui_sweep_setting.center / ui_unit_factor;
	ui_sweep_setting.step = ui_sweep_setting.step / ui_unit_factor;

	UI_Write_WORD(METER_UI_UNIT_ADDR, unit);
}

void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret)
{
	int start;
	//printf("freq change addr=%.4x\r\n", touch_ret->header.address);
	switch(touch_ret->header.address){
	case METER_UI_FREQ_START_ADDR:
		ui_sweep_setting.end = ui_sweep_setting.start + ui_sweep_setting.step * ui_sweep_setting.sample_n;
		Meter_UI_UpdateSweepSetting();
		break;
	case METER_UI_FREQ_STEP_ADDR:
		ui_sweep_setting.end = ui_sweep_setting.start + ui_sweep_setting.step * ui_sweep_setting.sample_n;
		Meter_UI_UpdateSweepSetting();
		break;
	case METER_UI_FREQ_END_ADDR:
		start = ui_sweep_setting.end - ui_sweep_setting.step * ui_sweep_setting.sample_n;
		if(start > 0) {
			ui_sweep_setting.start = start;
			Meter_UI_UpdateSweepSetting();
		} else {
			ui_sweep_setting = sweep_setting;
		}
		break;
	}

//	if(ui_sweep_setting.start < ui_sweep_setting.end)
//	{
//		ui_sweep_setting.center = (ui_sweep_setting.start + ui_sweep_setting.end)>>1;
//		ui_sweep_setting.mode = SWEEP;
//		Meter_UI_UpdateSweepSetting();
//		UI_SetText(METER_UI_MSG_ADDR, "Set OK");
//	}
//	else if(ui_sweep_setting.start == ui_sweep_setting.end)
//	{
//		ui_sweep_setting.center = ui_sweep_setting.start;
//		ui_sweep_setting.mode = SINGLE;
//		Meter_UI_UpdateSweepSetting();
//		UI_SetText(METER_UI_MSG_ADDR, "Set OK");
//	}
//	else
//	{
//		UI_SetText(METER_UI_MSG_ADDR, "Invalid setting");
//	}
	Meter_UI_UpdateUIFrequencyVar();
}


void Meter_UI_UpdateSweepSetting(void)
{
	sweep_setting.start = ui_sweep_setting.start * ui_unit_factor;
	sweep_setting.center = ui_sweep_setting.center * ui_unit_factor;
	sweep_setting.end = ui_sweep_setting.end * ui_unit_factor;
	sweep_setting.step = ui_sweep_setting.step * ui_unit_factor;

}


void Meter_UI_SetCenterFreq(u32 freq, u8 lock)
{
	printf("%d %d %d\r\n", freq, ui_sweep_setting.start, ui_sweep_setting.end);
	if((freq >= ui_sweep_setting.start) && (freq <= ui_sweep_setting.end)) {
		ui_sweep_setting.center = freq;
		Meter_UI_UpdateSweepSetting();
		UI_SetText(METER_UI_MSG_ADDR, "Target selected.");
	} else {
		UI_SetText(METER_UI_MSG_ADDR, "Invalid parameters.");
	}
	Meter_UI_UpdateUIFrequencyVar();
//	if(freq > ui_sweep_setting.start)
//	{
//		ui_sweep_setting.center = freq;
//		ui_sweep_setting.end = freq + ui_sweep_setting.step * (ui_sweep_setting.sample_n - 1); //ui_sweep_setting.center + (ui_sweep_setting.center - ui_sweep_setting.start);
//		ui_sweep_setting.mode = SWEEP;
//		Meter_UI_UpdateSweepSetting();
//		UI_SetText(METER_UI_MSG_ADDR, "Set OK (SWEEP MODE)");
//	}
//	else if(freq == ui_sweep_setting.start)
//	{
//		ui_sweep_setting.center = freq;
//		ui_sweep_setting.start = ui_sweep_setting.end = ui_sweep_setting.center;
//		ui_sweep_setting.mode = SINGLE;
//		Meter_UI_UpdateSweepSetting();
//		UI_SetText(METER_UI_MSG_ADDR, "Set OK (SINGLE MODE)");
//	}
//	else
//	{
//		UI_SetText(METER_UI_MSG_ADDR, "Invalid setting");
//	}

}

void Meter_UI_onCenterFreqChange(UARTDisplayReturn * touch_ret)
{
	Meter_UI_SetCenterFreq(ui_sweep_setting.center, 0);
}


void Meter_UI_UpdateUIFrequencyVar(void)
{
	UI_Write_DWORD(METER_UI_FREQ_START_ADDR, sweep_setting.start/ui_unit_factor);
	// UI_Write_DWORD(METER_UI_FREQ_CENTER_ADDR, sweep_setting.center/ui_unit_factor);

	UI_Write_DWORD(METER_UI_FREQ_STEP_ADDR, sweep_setting.step/ui_unit_factor);
	UI_Write_DWORD(METER_UI_TARGET_ADDR, sweep_setting.center/ui_unit_factor);

	UI_Write_DWORD(METER_UI_FREQ_END_ADDR, sweep_setting.end/ui_unit_factor);
}

void Meter_UI_onKeysTouched(UARTDisplayReturn * touch_ret)
{
	if(key_value==METER_UI_KEY_RUN_SWEEP) {
		switch(UI_Read_WORD(METER_UI_IFSWEEP_ADDR)) {
		case METER_UI_DOSWEEP:
			UI_SetText(METER_UI_MSG_ADDR, "Running sweep");
			Meter_UI_RunSweep();
			// pass through
		case METER_UI_NOSWEEP:
			UI_SetText(METER_UI_MSG_ADDR, "Measuring target.");
			Meter_UI_RunSingle();
			UI_SetText(METER_UI_MSG_ADDR, "Done");
			break;
		}

	}else if(key_value==METER_UI_KEY_CALIBRATE)
	{
		UI_SetText(METER_UI_MSG_ADDR, "Calibrating...");
		meter_calibrate();
		UI_SetText(METER_UI_MSG_ADDR, "Done....");
	}else if(key_value==METER_UI_KEY_SETCENTER)
	{
		Meter_UI_SetCenterFreq(UI_Read_DWORD(METER_UI_CUROSR_FREQ_ADDR), 0);
	}
}


void Meter_UI_onCursorUpdated(UARTDisplayReturn * touch_ret)
{
//	Point point = Meter_UI_PositionMap(&sample_data.gamma);
//	meter_print_value(&sample_data);
	if(display_index==0) return;
	UI_SetVarIconPosition(0x5000, global_line.points[cursor_value].x - 8,
								  global_line.points[cursor_value].y - 8);
	UI_SetVarIconPosition(0x5036, amplitude_line.points[cursor_value].x - 8,
						   	   	  amplitude_line.points[cursor_value].y - 8);
//	SampleData * meter_value = &history_value[cursor_value];
	Meter_UI_CaculateParams(&history_value[cursor_value]);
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
		Meter_UI_CaculateParams(history_value);
	} else {
		UI_SetText(METER_UI_MSG_ADDR, "ERROR.");
	}

	return 0;
}

int Meter_UI_RunSingle(void)
{
	SampleData sample_data = meter_single_point(sweep_setting.center);
//	printf("Single point=%d\r\n", sweep_setting.center);
	Point point = Meter_UI_PositionMap(&sample_data.gamma);
	meter_print_value(&sample_data);
	UI_SetVarIconPosition(0x5000, point.x - 8, point.y - 8);
	Meter_UI_CaculateParams(&sample_data);
	return 0;
}

void Meter_UI_CaculateParams(SampleData * sample_data)
{
	ComplexData *gamma = &sample_data->gamma;
	ComplexData z_a = *gamma;
	ComplexData z_b = *gamma;

	ComplexData z;
	double amp = sqrt(gamma->real*gamma->real + gamma->imag*gamma->imag);
	double vswr = (1 + amp) / (1 - amp);
	double rl = -20 * log10(amp);
	double deg = 360.0 * atan2(gamma->imag, gamma->real) / (2*PI);

//	if(gamma->imag < 1e-2) {
//		if(gamma->imag *gamma->real >0 ) deg = 0;
////		else deg = 180;
//	}
//	if(deg<0) {
//		deg = 180 - deg;
//	}
	z_a.real = z_a.real + 1;
	z_b.real = 1 - z_b.real;
	complex_div(&z_a, &z_b, &z);
//	z.real *= 50;
//	z.imag *= 50;

	vswr = (vswr>9999.0)?9999.99:vswr;
	vswr = (vswr<-9999.0)?-9999.99:vswr;

	UI_Write_DWORD(METER_UI_CUROSR_FREQ_ADDR, sample_data->freq/ui_unit_factor);
	UI_Write_f32(METER_UI_ZREAL_ADDR, z.real);
	UI_Write_f32(METER_UI_ZIMAG_ADDR, z.imag);
	UI_Write_f32(METER_UI_GREAL_ADDR, gamma->real);
	UI_Write_f32(METER_UI_GIMAG_ADDR, gamma->imag);
	UI_Write_f32(METER_UI_VSWR_ADDR, vswr);
	UI_Write_f32(METER_UI_RL_ADDR, rl);
	UI_Write_f32(METER_UI_PHI_ADDR, amp);
	UI_Write_f32(METER_UI_DEG_ADDR, deg);


	printf("Gamma="FORMAT_COMPLEX"\r\n", FORMAT_COMPLEX_VALUES((*gamma)));
	printf("Z="FORMAT_COMPLEX"\r\n", FORMAT_COMPLEX_VALUES(z));
	printf("phi=%lf deg=%lf\r\n", amp, deg);
	printf("VSWR=%.4f\r\n", vswr);
	printf("RL=%.4lf\r\n", rl);
}


void Meter_UI_Loop(void)
{
	if(meter_loop) {
		printf("Loop\r\n");
	}
}

