#include "meter.h"
#include "stdio.h"
#include "string.h"
#include "math.h"
#include "arm_math.h"
#include "led.h"

extern ComplexData calibrate_value[];

ClkLink link0;
ClkLink link1;
SweepSetting sweep_setting;
u32 meter_frequence = 0;
//I2S_FRAME  meter_buf[METER_RESULT_BUF_SIZE * 4];
//I2S_FRAME * meter_result_ref = meter_buf + 0;
//I2S_FRAME * meter_result_res = meter_buf + METER_RESULT_BUF_SIZE*2;

u32 meter_IF = METER_STARTUP_IF;
float  Wn_r[METER_RESULT_BUF_SIZE];
float  Wn_i[METER_RESULT_BUF_SIZE];
arm_matrix_instance_f32 Wn_r_mat;
arm_matrix_instance_f32 Wn_i_mat;
u16 sample_size = 256;
u16 sample_pos = 0;
extern Line global_line;

void meter_uart_display(u16 key);
int meter_main(int argc, char **args);
int meter_raw(u32 freq);

UARTDisplayTouchMap single_btn_touch;
UARTDisplayTouchMap start_freq_update, center_freq_update, end_freq_update;

void meter_init(void)
{
	IIC_Init(); // initialize IIC
	I2S_Init(); // initialize I2S for WM8782

	Si5351_Init(); // initialize Si5351

	link0.clkx =SI5351_CLK1;
	link0.pllx = SI5351_PLLA;
	link0.freq = METER_STARTUP_FREQ - METER_STARTUP_IF;
	link0.drv =  SI5351_DRV_6;

	link1.clkx =SI5351_CLK2;
	link1.pllx = SI5351_PLLB;
	link1.freq = METER_STARTUP_FREQ;
	link1.drv =  SI5351_DRV_6;

	Si5351_InitClk(&link0);
	Si5351_InitClk(&link1);
	printf("ConfigClkLink0\r\n");
	Si5351_ConfigClkLink(&link0);
	printf("ConfigClkLink1\r\n");
	Si5351_ConfigClkLink(&link1);
	Si5351_EnableClk(link0);
	Si5351_EnableClk(link1);

	sweep_setting.start = 1e6;
	sweep_setting.step = 1e6;
	sweep_setting.end = 100e6;
	//sweep_setting.center = (sweep_setting.start + sweep_setting.step)>>1;
	//sweep_setting.sample_n = 100;
	meter_single_set_frequency(METER_STARTUP_FREQ);
	meter_set_if(METER_STARTUP_IF);
	cmd_register("meter", "format", meter_main);
	printf("SampleData size=%d\r\n", sizeof(SampleData));
	meter_clk_power_down();

	single_btn_touch.address = 0x0000;
	single_btn_touch.var_p = NULL;
	single_btn_touch.callback = meter_uart_display;
	single_btn_touch.data_type = DATA_WORD;
	UART_Display_SetTouchCallback(&single_btn_touch);

	start_freq_update.address = 0x2000;
	start_freq_update.callback = NULL;
	start_freq_update.data_type = DATA_DWORD;
	start_freq_update.var_p = &sweep_setting.start;
	UART_Display_SetTouchCallback(&start_freq_update);

	center_freq_update.address = 0x2004;
	center_freq_update.callback = NULL;
	center_freq_update.data_type = DATA_DWORD;
	center_freq_update.var_p = &sweep_setting.center;
	UART_Display_SetTouchCallback(&center_freq_update);

	end_freq_update.address = 0x2008;
	end_freq_update.callback = NULL;
	end_freq_update.data_type = DATA_DWORD;
	end_freq_update.var_p = &sweep_setting.end;
	UART_Display_SetTouchCallback(&end_freq_update);
}

void meter_uart_display_update_freq()
{

}

void meter_uart_display(u16 key)
{
	if(key==0x000) {

		meter_sweep_display();
	}
}

int meter_main(int argc, char **args)
{
	printf("Meter\r\n");
	int resolve = -1;
	if(argc<=0) return resolve;
	char *action = args[0];
	if(strcmp(action, "single_exp")==0){
		meter_single_exp(meter_frequence);
		resolve = 1;
	}

	else if(strcmp(action, "sweep_exp")==0)
	{
		meter_sweep_exp();
		resolve = 1;
	}
	else if(strcmp(action, "sweep_display")==0) {
		meter_sweep_display();
		resolve = 1;
	}
	else if(strcmp(action, "calibrate")==0)
	{

	}
	else if(strcmp(action, "test")==0)
	{
		I2S_Receive_test();
		resolve = 1;
	}
	else if(strcmp(action, "set")==0)
	{
		u32 start,step,end;
		if(strcmp(args[1], "sweep")==0)
		{
			if(sscanf(args[2], "%lu:%lu:%lu", &start, &step, &end)==3)
			{
				meter_sweep_set_sweep(start, step, end);
				resolve = 1;
			}
		}else if(strcmp(args[1], "single")==0)
		{
			u32 freq;
			if(sscanf(args[2], "%lu", &freq)>0) {
				meter_single_set_frequency(freq);
				resolve = 1;
			}
		}else if(strcmp(args[1], "if")==0)
		{
			u32 freq;
			if(sscanf(args[2], "%lu", &freq)>0) {
				meter_set_if(freq);
				resolve = 1;
			}
		}
	}
	if(resolve==1)
	{
		return 0;
	}
	printf("Error.\r\n");
	return -1;
}

int meter_single_set_frequency(u32 freq)
{
	meter_frequence = freq;
	printf("Single frequency set to %lu\r\n", freq);
	meter_set_freq(meter_frequence);
	return 0;
}

int meter_sweep_set_sweep(u32 start, u32 step, u32 end)
{
	sweep_setting.start = start;
	sweep_setting.step = step;
	sweep_setting.end = end;
	printf("Sweep will from %luHz to %luHz at %luHz step.\r\n", start, end, step);
	return 0;
}

int meter_calibrate(void)
{
	return 0;
}


int meter_sweep_general(sample_handler handler)
{
	u32 start = sweep_setting.start;
	u32 center = sweep_setting.center;
	u32 end = sweep_setting.end;
	u32 step = sweep_setting.step;
	//u32 step = (end - start)/(sweep_setting.sample_n - 1);
	SampleData sample_data;
	u32 *freq = &sample_data.freq;

	printf("Sweep: Start=%ld, Center=%ld, End=%ld, Step=%ld\r\n",
			start, center, end, step);

	//double * ret_data_num = sa,;//(double *) (ret_data_freq + 1);
	double * res_r = &sample_data.reflect.real;//ret_data_num + 0;
	double * res_i = &sample_data.reflect.imag;
	double * ref_r = &sample_data.incidence.real;
	double * ref_i = &sample_data.incidence.imag;

	meter_clk_power_up();

	meter_prepare_freq(start);
	meter_apply_freq();
	for(u32 sfreq=start;sfreq<=end;sfreq+=step)
	{
		delay_us(600); // wait for si5351 stable
		I2S_Commit_DMA_Receive(sample_size);
		if(sfreq>start) {
			handler(&sample_data);
		}
		*freq = sfreq;
		meter_prepare_freq(sfreq + step);
		meter_sample(ref_r, ref_i, res_r, res_i);
		meter_apply_freq();
	}

	delay_us(600);
	I2S_Commit_DMA_Receive(sample_size);
	meter_sample(ref_r, ref_i, res_r, res_i);
	handler(&sample_data);
	meter_clk_power_down(); // disable si5351 clock output
	return 1;
}


u8 meter_sweep_cmd_handler(SampleData * sample_data_p)
{
	cmd_binary_transmit((u8 *) sample_data_p, sizeof(SampleData));
	return 1;
}

int meter_sweep_exp(void)
{
	return meter_sweep_general(meter_sweep_cmd_handler);
}

int display_index = 0;
u8 meter_sweep_display_handler(SampleData * sample_data_p)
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
	printf("Value %lf %lfj\r\n", sample_data_p->reflect.real, sample_data_p->reflect.imag);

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

int meter_sweep_display(void)
{
	display_index = 0;
	meter_sweep_general(meter_sweep_display_handler);
	UI_draw_global_line();
	return 0;
}

int meter_single_exp(u32 freq)
{
	double ref_r=0, ref_i=0;
	double res_r=0, res_i=0;
	meter_clk_power_up();
	I2S_Commit_DMA_Receive(sample_size);
	meter_sample(&ref_r, &ref_i, &res_r, &res_i);
	printf("length:1\r\n");
	printf("[%lu][%lf,%lf][%lf,%lf]\r\n", freq, res_r, -res_i, ref_r, -ref_i);
	meter_clk_power_down();
	//printf("lenght: %d\r\n", i);
	return 1;
}

int meter_sample(double *ref_r, double *ref_i, double *res_r, double *res_i)
{
	//double
	*ref_r=0; *ref_i=0; *res_r=0; *res_i=0;
	//double res_r=0, res_i=0, ref_temp, res_temp;
	double ref_temp, res_temp;
	u16 i = 0;
	I2S_DFRAME df;
	while(I2S_Retrieve_next(&df)){
		ref_temp = (double) (int) df.right;
		res_temp = (double) (int) df.left;
		*ref_r += ref_temp * Wn_r[i];
		*ref_i += ref_temp * Wn_i[i];
		*res_r += res_temp * Wn_r[i];
		*res_i += res_temp * Wn_i[i];
		i++;
	}
	return 1;
}


void meter_calc_diff_f32(float *ref, float *res, u16 size)
{
	float result_r, result_i;
	arm_matrix_instance_f32 result_r_mat = {
			numRows: 1,
			numCols: 1,
			pData: &result_r,
	};
	arm_matrix_instance_f32 result_i_mat = {
			numRows: 1,
			numCols: 1,
			pData:&result_i
	};

	arm_matrix_instance_f32 res_mat = {
			numRows: 1,
			numCols: size,
			pData: res,
	};
	arm_matrix_instance_f32 ref_mat = {
			numRows: 1,
			numCols: size,
			pData: ref,
	};
	if(arm_mat_mult_f32(&res_mat, &Wn_r_mat, &result_r_mat)==ARM_MATH_SIZE_MISMATCH) printf("ERR\r\n");
	if(arm_mat_mult_f32(&res_mat, &Wn_i_mat, &result_i_mat)==ARM_MATH_SIZE_MISMATCH) printf("ERR\r\n");
	printf("[%f,%f]", result_r, -result_i);
	if(arm_mat_mult_f32(&ref_mat, &Wn_r_mat, &result_r_mat)==ARM_MATH_SIZE_MISMATCH) printf("ERR\r\n");
	if(arm_mat_mult_f32(&ref_mat, &Wn_i_mat, &result_i_mat)==ARM_MATH_SIZE_MISMATCH) printf("ERR\r\n");
	printf("[%f,%f]\r\n", result_r, -result_i);

}

void meter_calc_diff_f64(double *ref, double *res, u16 size)
{
	double ref_r=0, ref_i=0;
	double res_r=0, res_i=0;
	for(u16 i=0;i<size;i++){
		ref_r += ref[i] * Wn_r[i];
		ref_i += ref[i] * Wn_i[i];
		res_r += res[i] * Wn_r[i];
		res_i += res[i] * Wn_i[i];
	}
	printf("[%lf,%lf]", res_r, -res_i);
	printf("[%lf,%lf]\r\n", ref_r, -ref_i);
}

void meter_calc_diff_int32(int *ref, int *res, u16 size)
{
	double ref_r=0, ref_i=0;
	double res_r=0, res_i=0;
	for(u16 i=0;i<size;i++){
		ref_r += ((double ) ref[i]) * Wn_r[i];
		ref_i += ((double ) ref[i]) * Wn_i[i];
		res_r += ((double ) res[i]) * Wn_r[i];
		res_i += ((double ) res[i]) * Wn_i[i];
	}
	printf("[%lf,%lf]", res_r, -res_i);
	printf("[%lf,%lf]\r\n", ref_r, -ref_i);
}

void meter_meter(u32 freq)
{
	meter_set_freq(freq);
}

void meter_set_freq(u32 freq)
{
	link0.freq = freq - meter_IF;
	link1.freq = freq;
//	Si5351_Init(); // initialize Si5351
	Si5351_ConfigClkLink(&link0);
	Si5351_ConfigClkLink(&link1);
}

void meter_prepare_freq(u32 freq)
{
	link0.freq = freq - meter_IF;
	link1.freq = freq;
	Si5351_SetClkConfig(&link0);
	Si5351_SetClkConfig(&link1);
}

void meter_apply_freq(void)
{
	Si5351_ApplyClkConfig(&link0);
	Si5351_ApplyClkConfig(&link1);
}

void meter_clk_power_up(void)
{
	Si5351_PowerUpClk(&link0);
	Si5351_PowerUpClk(&link1);
}

void meter_clk_power_down(void)
{
	Si5351_PowerDownClk(&link0);
	Si5351_PowerDownClk(&link1);
}

void meter_set_if(u32 freq)
{
	meter_IF = freq;
	sample_pos = (u16) (freq* sample_size / I2S_SAMPLE_RATE) + 1;
	printf("sample pos %d\r\n", sample_pos);
	for(int i=0;i<sample_size;i++)
	{
		Wn_r[i] = arm_cos_f32(i * sample_pos * 2 * PI / sample_size);
		Wn_i[i] = arm_sin_f32(i * sample_pos * 2 * PI / sample_size);
	}
	Wn_r_mat.numCols = 1;
	Wn_r_mat.numRows = sample_size;
	Wn_i_mat.numCols = 1;
	Wn_i_mat.numRows = sample_size;

	Wn_r_mat.pData = Wn_r;
	Wn_i_mat.pData = Wn_i;

}

/**
 * result = c1 / c2;
 */
void complex_div(ComplexData *c1, ComplexData *c2, ComplexData *result)
{
	double a = c1->real;
	double b = c1->imag;
	double c = c2->real;
	double d = c2->imag;
	double magnitude = (c*c + d*d);
	result->real = (a*c + b*d)/magnitude;
	result->imag = (-a*d + b*c)/magnitude;
}

/**
 * result = c1 * c2
 */
void complex_mul(ComplexData *c1, ComplexData *c2, ComplexData *result)
{
	double a = c1->real;
	double b = c1->imag;
	double c = c2->real;
	double d = c2->imag;
	result->real = a*c - b*d;
	result->imag = c*b + a*d;
}

//int meter_sweep(void)
//{
//	u32 start = sweep_setting.start;
//	u32 step = sweep_setting.step;
//	u32 end = sweep_setting.end;
//	float * res_buf = (float *) meter_buf;
//	float * ref_buf = res_buf + sample_size;
//	printf("length:%lu\r\n", (end- start)/step + 1);
//	for(u32 freq=start;freq<=end;freq+=step)
//	{
//		meter_set_freq(freq);
//		printf("[%lu]", freq);
//		I2S_Receive_f32((float *) res_buf, (float *) ref_buf, sample_size);
//		meter_calc_diff_f32((float *) ref_buf, (float *) res_buf, sample_size);
//	}
//	return 1;
//}

//int meter_single(u32 freq)
//{
//	float * res_buf = (float *) meter_buf;
//	float * ref_buf = res_buf + sample_size;
//	meter_set_freq(freq);
//	printf("length:1\r\n[%lu]", freq);
//	I2S_Receive_f32((float *) res_buf, (float *) ref_buf, sample_size);
//	meter_calc_diff_f32((float *) ref_buf, (float *) res_buf, sample_size);
//	return 1;
//}

