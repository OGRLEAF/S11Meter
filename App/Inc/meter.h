#include "sys.h"
#include "si5351.h"
#include "i2s.h"
#include "cmd.h"

typedef struct {
	u32 start;
	u32 step;
	u32 end;
} SweepSetting;


#define METER_RESULT_BUF_SIZE 1024
#define METER_STARTUP_FREQ 1e6
#define METER_STARTUP_IF 2000

void meter_init(void);
void meter_meter(u32 freq);
void meter_set_freq(u32 freq);
int meter_sample(double *ref_r, double *ref_i, double *res_r, double *res_i);
int meter_single(u32 freq);
int meter_sweep_exp(void);

int meter_single_exp(u32 freq);
int meter_sweep(void);

int meter_single_set_frequency(u32 freq);
int meter_sweep_set_sweep(u32 start, u32 step, u32 end);
void meter_calc_diff_f32(float *ref, float *res, u16 size);
void meter_calc_diff_f64(double *ref, double *res, u16 size);
void meter_set_if(u32 freq);

void meter_prepare_freq(u32 freg);
void meter_apply_freq(void);

void meter_clk_power_up(void);
void meter_clk_power_down(void);
