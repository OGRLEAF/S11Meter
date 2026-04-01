#include "sys.h"

#define I2S_SAMPLE_RATE 46875
#define I2S_WAIT_RX(__Handle__) while((__Handle__.Instance->SR & 0b1)==0)

#define I2S_DMA_TRIG_BUF 128
#define I2S_DMA_MAX_SAMPLE_LENGTH (1024 + I2S_DMA_TRIG_BUF)
#define I2S_DMA_MAX_FRAME_LENGTH I2S_DMA_MAX_SAMPLE_LENGTH<<1U

//#define ENABLE_TEST
typedef struct _I2S_24B
{
	u8 d[3];
} I2S_24B;

typedef struct {
	int left;
	int right;
} I2S_DFRAME;
typedef u32 I2S_FRAME;

void I2S_Init(void);
void I2S_Receive_test(void);
void I2S_Receive(I2S_FRAME *i2s_data_l, I2S_FRAME *i2s_data_r, u16 size);
void I2S_Receive_f32(float *i2s_data_l, float *i2s_data_r, u16 size);
void I2S_Receive_f64(double *i2s_data_l, double *i2s_data_r, u16 size);
void SPI2_IRQHandler(void);
void I2S_Wait_Left_Start(void);
void I2S_Wait_Trigger(int threshold);
u8 I2S_Read_Once_32b(u8 *ch, int *ret);
//u8 I2S_Read_Once_32b_bad(u8 *ch, int *ret);

void I2S_Retrieve_from_trig(void);
u16 * I2S_Commit_DMA_Receive(u16 length);
void I2S_Retrieve_DMA_Receive(int * ref, int * res, u16 length);

//
void I2S_Retrieve_next_init(int length);
u8 I2S_Retrieve_next(I2S_DFRAME *ret);

void I2S_DMA_Enable_On_Trig(I2S_HandleTypeDef *hi2s, uint16_t *pData, uint16_t Size);
