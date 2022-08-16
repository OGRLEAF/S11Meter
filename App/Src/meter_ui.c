#include "meter_ui.h"

SweepSetting ui_sweep_setting;
extern SweepSetting sweep_setting;
UARTDisplayTouchMap single_btn_touch;
UARTDisplayTouchMap start_freq_update, center_freq_update, end_freq_update;
Line global_line;
u16 key_value = 0xffff;

// Defined touch handle functions
void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret);
void Meter_UI_UpdateUIFrequencyVar(void);
void Meter_UI_onKeysTouched(UARTDisplayReturn * touch_ret);
int Meter_UI_RunSweep(void);


void Meter_UI_Init(void)
{
	UART_Display_Init();
	UART_Display_Reset();


	for(int i=0;i<UI_CHART_N;i++){
		global_line.points[i].x = i*4;
		global_line.points[i].y = i*i/25;
	}
	UI_DrawLine(0x1000, &global_line);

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

	ui_sweep_setting = sweep_setting;

	Meter_UI_UpdateUIFrequencyVar();
}


void Meter_UI_onFreqChange(UARTDisplayReturn * touch_ret)
{
	if(ui_sweep_setting.start <= ui_sweep_setting.end) {
		ui_sweep_setting.center = (ui_sweep_setting.start + ui_sweep_setting.end)>>1;
		sweep_setting = ui_sweep_setting;
	} else {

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
		Meter_UI_RunSweep();
	}
}


int display_index = 0;
extern ComplexData calibrate_value[];
u8 Meter_UI_SweepPointHandler(SampleData * sample_data_p)
{
	ComplexData temp;
	ComplexData cali_value;

	float index = sample_data_p->freq / 1.0e6;
	ComplexData * v1 = calibrate_value + ((int) index);
	ComplexData * v2 = v1 + 1;
	float offset = index - ((int) index) ;
	//printf("index%f, offset=%f\r\n", index, offset);

	cali_value.real = v1->real*(1-offset) + v2->real*offset;
	cali_value.imag = v1->imag*(1-offset) + v2->imag*offset;
	complex_div(&sample_data_p->reflect, &sample_data_p->incidence, &temp);
	complex_mul(&temp, &cali_value, &temp);
	//printf("Value %lf %lfj\r\n", sample_data_p->reflect.real, sample_data_p->reflect.imag);

	if(temp.real<-1) {
		temp.real = -1;
	}else if(temp.real>1) {
		temp.real = 1;
	}
	if(temp.imag<-1) {
		temp.imag = -1;
	}else if(temp.imag>1) {
		temp.imag = 1;
	}

	u16 pos_x = 0, pos_y = 0;
	pos_x = temp.real * 220 + 220;
	pos_y = temp.imag * 220 + 220;

	global_line.points[display_index].x = pos_x;
	global_line.points[display_index].y = pos_y;
	display_index += 1;
	return 0;
}

int Meter_UI_RunSweep(void)
{
	display_index = 0;
	meter_sweep_general(Meter_UI_SweepPointHandler);
	UI_DrawLine(0x1000, &global_line);
	return 0;
}

