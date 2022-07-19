#include "meter.h"
#include "stdio.h"
#include "string.h"
#include "math.h"
#include "arm_math.h"
#include "led.h"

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
int meter_main(int argc, char **args);
int meter_raw(u32 freq);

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
	sweep_setting.end = 10e6;
	meter_single_set_frequency(METER_STARTUP_FREQ);
	meter_set_if(METER_STARTUP_IF);
	cmd_register("meter", "format", meter_main);
	meter_clk_power_down();
}

void fft_f64_init(void)
{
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
	printf("Single frequence set to %lu\r\n", freq);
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

int meter_sweep_exp(void)
{
	u32 start = sweep_setting.start;
	u32 step = sweep_setting.step;
	u32 end = sweep_setting.end;
	u8  ret_data[sizeof(u32) + sizeof(double)*4];
	u32 *ret_data_freq = (u32 *) ret_data;
	double * ret_data_num = (double *) (ret_data_freq + 1);
	double * res_r = ret_data_num + 0;
	double * res_i = ret_data_num + 1;
	double * ref_r = ret_data_num + 2;
	double * ref_i = ret_data_num + 3;
	u32 length = (end - start)/step + 1;
	meter_clk_power_up();
	cmd_binary_transmit((u8 *) &length, 4);
	u32 *freq = ret_data_freq;
	meter_prepare_freq(start);
	meter_apply_freq();
	for(u32 sfreq=start;sfreq<=end;sfreq+=step)
	{
		delay_us(600); // wait for si5351 stable
		I2S_Commit_DMA_Receive(sample_size);
		if(sfreq>start) {
			cmd_binary_transmit(ret_data, 36);
		}
		*freq = sfreq;
		meter_prepare_freq(sfreq + step);
		meter_sample(ref_r, ref_i, res_r, res_i);
		meter_apply_freq();
	}
	delay_us(600);
	I2S_Commit_DMA_Receive(sample_size);
	meter_sample(ref_r, ref_i, res_r, res_i);
	cmd_binary_transmit(ret_data, 36);
	meter_clk_power_down();
	return 1;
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

//int meter_raw(u32 freq)
//{
//	int recv_size = sample_size;
//	I2S_FRAME * ref_buf = (I2S_FRAME *) meter_buf;
//	I2S_FRAME * res_buf = ref_buf + recv_size;
//	printf("[RX]\r\n[left: %d, right: %d]\r\n", recv_size, recv_size);
//	I2S_Receive(res_buf, ref_buf, recv_size);
//	cmd_direct_write((u8 *) ref_buf, recv_size*8);
//	return 1;
//}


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

