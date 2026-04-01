#include "meter_cmd.h"
#include "stdio.h"
#include "string.h"

extern SweepSetting sweep_setting;
int meter_cmd_main(int argc, char **args);


void meter_cmd_init(void)
{
	cmd_register("meter", "format", meter_cmd_main);

}

int meter_cmd_main(int argc, char **args)
{
	printf("Meter\r\n");
	int resolve = -1;
	if(argc<=0) return resolve;
	char *action = args[0];
	if(strcmp(action, "single_exp")==0){
		// meter_single_exp(meter_frequence);
		resolve = 1;
	}

	else if(strcmp(action, "sweep_exp")==0)
	{
		//meter_sweep_exp();
		resolve = 1;
	}
	else if(strcmp(action, "calibrate")==0)
	{
		meter_calibrate();
		resolve = 1;
		return 0;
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
