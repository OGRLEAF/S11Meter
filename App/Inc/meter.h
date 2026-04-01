#include "sys.h"

#ifdef _METER_LIB
#else
#define _METER_LIB

#include "si5351.h"
#include "i2s.h"

typedef enum {
	SWEEP,
	SINGLE
} SweepMode;

typedef enum {
	RUNNING,
	WAITING
} MeterState;

typedef struct {
	u32 start;
	u32 step;
	u32 end;
	u32 center;
	u32 sample_n;
	SweepMode mode;
	MeterState state;
} SweepSetting;

typedef struct {
	double real;
	double imag;
} ComplexData;

typedef struct {
	u32 freq;
	u32 _reserved;
	ComplexData reflect;
	ComplexData incidence;
	ComplexData gamma;
	ComplexData _raw;
} SampleData;

#define FORMAT_COMPLEX "%.4lf%c%.4lfj"

#define FORMAT_COMPLEX_VALUES(value) (value.real), ((value.imag)>=0?'+':'-'), ((value.imag)>=0?value.imag:-value.imag)

#define complex_sub(x, y) x

typedef u8(*sample_handler)(SampleData *) ;

#define METER_RESULT_BUF_SIZE 1024
#define METER_STARTUP_FREQ 1e6
#define METER_STARTUP_IF 2000
#define METER_MAX_SAMPLE_N 100
#define MAX_CALIBRATE_VALUE 100
void meter_init(void);
void meter_meter(u32 freq);


void meter_set_freq(u32 freq);
int meter_sample(double *ref_r, double *ref_i, double *res_r, double *res_i);
int meter_process_sample(ComplexData *incidence, ComplexData *reflect);
int meter_single(u32 freq);
int meter_sweep_exp(void);

void meter_calibrate(void);

int meter_sweep_general(sample_handler handler);
SampleData meter_single_point(u32 freq);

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

void meter_print_value(SampleData *data);
void meter_calibrate_value(SampleData * sample_data_p);

void complex_div(ComplexData *c1, ComplexData *c2, ComplexData *result);
void complex_mul(ComplexData *c1, ComplexData *c2, ComplexData *result);
#endif
