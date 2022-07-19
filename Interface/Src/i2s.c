#include "i2s.h"
#include "stdio.h"
#include "string.h"
#include "uart.h"
#include "cmd.h"
#include "led.h"
#include "malloc.h"
#define SIZE 1024
#define TRIGGER_LEVEL 4000

extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_tx;
I2S_HandleTypeDef hi2s2;
DMA_HandleTypeDef hdma_spi2_rx;
u8 dma_rx = 0;
u32 _data_buf[I2S_DMA_MAX_FRAME_LENGTH];

int I2S_Main(int argc, char ** args);

void I2S_Init(void)
{
	  hi2s2.Instance = SPI2;		// 使用I2S2接口，这里I2S2和SPI2共用了外设硬件
	  hi2s2.Init.Mode = I2S_MODE_MASTER_RX;		// 配置为主模式接受
	  hi2s2.Init.Standard = I2S_STANDARD_MSB;	// 配置为左对齐
	  hi2s2.Init.DataFormat = I2S_DATAFORMAT_24B;	// 使用16bit的采样精度
	  hi2s2.Init.MCLKOutput = I2S_MCLKOUTPUT_ENABLE;	// 开启主时钟输出
	  hi2s2.Init.AudioFreq = I2S_AUDIOFREQ_48K;		// 自动配置采样频率为48kHz
	  if (HAL_I2S_Init(&hi2s2) != HAL_OK)
	  {
	    printf("[I2S_Init] HAL_I2S_Init Failed.");
	  }
	  //__HAL_I2S_ENABLE_IT(&hi2s2, I2S_IT_RXNE);
	  __HAL_I2S_ENABLE(&hi2s2);

	  cmd_register("I2S", "format", I2S_Main);
}


int I2S_Main(int argc, char ** args){
	printf("i2s: %d\r\n", argc);
	if(strcmp("SWEEP", args[0])==0){
		printf("Start sweep\r\n");
	}
	return 0;
}


#ifdef ENABLE_TEST
#define TEST_LENGTH 256
#define TEST_DATA_LENGTH TEST_LENGTH<<1U
int dr_buffer[TEST_LENGTH<<1U];
int dr_left[TEST_LENGTH];
int dr_right[TEST_LENGTH];
u8 test_flag = 0;
void I2S_Receive_test(void){
	printf("Follow dma test\r\n");
	I2S_DFRAME df;
	int len=0, i=0;
	I2S_Commit_DMA_Receive(TEST_LENGTH);
	while(I2S_Retrieve_next(&df)){
		dr_buffer[i<<1] = df.left;
		dr_buffer[(i<<1) + 1] = df.right;
		i++;
		len++;
	}
	for(int i=0;i<len;i++)
	{
		printf("%d %d; ", dr_buffer[i<<1], dr_buffer[(i<<1)+1]);
	}
	printf("\r\n");
	printf("length: %d\r\n", len);
};
#else
void I2S_Receive_test(void){}
#endif


u16* I2S_Commit_DMA_Receive(u16 length)
{
	u16 frame_num = length << 1;
	dma_rx = 0;
	u16 * data_buf = (u16 *)_data_buf;
	__disable_irq();
	I2S_Wait_Left_Start();
	//I2S_Wait_Trigger(0);
	//HAL_I2S_Receive_DMA(&hi2s2, data_buf, frame_num);
	I2S_DMA_Enable_On_Trig(&hi2s2, data_buf, frame_num<<1);
	I2S_Retrieve_next_init(length);
	__enable_irq();
	return data_buf;
}

void I2S_Retrieve_DMA_Receive(int * ref, int * res, u16 length)
{
	while(dma_rx==0);
	u16 * pData = hi2s2.pRxBuffPtr;
	for(int i=0;i<length;i++)
	{
		ref[i] = ((int) (pData[0]<<16 | pData[1]>>16))>>8;
		res[i] = ((int) (pData[2]<<16 | pData[3]>>16))>>8;
		pData += 4;
	}
}

int i2s_next_i = 0;
int i2s_next_remain = 0;
u32 *i2s_next_p;
void I2S_Retrieve_next_init(int length)
{
	i2s_next_i = 0;
	i2s_next_remain = length * 4;
	i2s_next_p = (u32 *) hi2s2.pRxBuffPtr;
}

u8 I2S_Retrieve_next(I2S_DFRAME *ret)
{
	u16 * pData = (u16 *) i2s_next_p;
    if(i2s_next_remain==0) return 0;
    i2s_next_remain -= 4;
	while(__HAL_DMA_GET_COUNTER(&hdma_spi2_rx)>i2s_next_remain){
	}
	ret->left = ((int) (pData[0]<<16 | pData[1]>>16))>>8;
	ret->right = ((int) (pData[2]<<16 | pData[3]>>16))>>8;
	//i2s_next_p+=4;
	i2s_next_p+=2;
	return 1;
}

void I2S_Retrieve_from_trig(void)
{
	I2S_DFRAME df;
	int old = -1;
	I2S_Retrieve_next(&df);
	old = df.right;
	while(1){
		I2S_Retrieve_next(&df);
		if(df.right<0 && old>0){
			break;
		}
		old = df.right;
	}
}

void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s)
{
	dma_rx = 1;
}


void I2S_Receive(I2S_FRAME *i2s_data_l, I2S_FRAME *i2s_data_r, u16 size)
{
	hi2s2.RxXferCount = size*2;
	hi2s2.RxXferSize = size*2;
	int temp = 0, temp_old = 0;
	u16 idx_l=0, idx_r = 0;
	u8 ch;
	__disable_irq();
	I2S_Wait_Left_Start();

	while(1){
		I2S_Read_Once_32b(&ch, &temp);
		//temp = temp>>8;
		if(ch){
			if(temp_old>0 && temp<0){
				break;
			}
			temp_old = temp;
		}
	}
	LED_OFF;
	while(hi2s2.RxXferCount > 0U){
		I2S_Read_Once_32b(&ch, &temp);
		//temp = temp>>8;
		if(ch)
		{
			i2s_data_r[idx_r++] = temp;
		}else {
			i2s_data_l[idx_l++] = temp;
		}
		hi2s2.pRxBuffPtr++;
		hi2s2.RxXferCount--;
	}
	__enable_irq();
}

void I2S_Receive_f32(float *i2s_data_l, float *i2s_data_r, u16 size)
{
	hi2s2.RxXferCount = size*2;
	hi2s2.RxXferSize = size*2;
	int temp = 0, temp_old = 0;
	u16 idx_l=0, idx_r = 0;
	u8 ch;
	__disable_irq();
	I2S_Wait_Left_Start();
	while(1){
		I2S_Read_Once_32b(&ch, &temp);
		if(ch)
		{
			if(temp_old<0 && temp>0){
				break;
			}
			temp_old = temp;
		}
	}
	while(hi2s2.RxXferCount > 0U){
		I2S_Read_Once_32b(&ch, &temp);
		if(ch)
		{
			i2s_data_r[idx_r++] = (float) temp;
		}else {
			i2s_data_l[idx_l++] = (float) temp;
		}
		hi2s2.pRxBuffPtr++;
		hi2s2.RxXferCount--;
	}
	__enable_irq();
}


void I2S_Receive_f64(double *i2s_data_l, double *i2s_data_r, u16 size)
{
	hi2s2.RxXferCount = size*2;
	hi2s2.RxXferSize = size*2;
	int temp = 0;
	u16 idx_l=0, idx_r = 0;
	u8 ch;
	__disable_irq();
	I2S_Wait_Trigger(0);
//	int temp_old = 0;
//	while(1){
//		I2S_Read_Once_32b(&ch, &temp);
//		//temp = temp>>8;
//		if(ch){
//			if(temp_old<0 && temp>0){
//				break;
//			}
//			temp_old = temp;
//		}
//	}
	while(hi2s2.RxXferCount > 0U){
		I2S_Read_Once_32b(&ch, &temp);
		if(ch)
		{
			i2s_data_r[idx_r++] = (double) temp;
		}else {
			i2s_data_l[idx_l++] = (double) temp;
		}
		hi2s2.pRxBuffPtr++;
		hi2s2.RxXferCount--;
	}
	__enable_irq();
}


void I2S_Wait_Left_Start(void)
{
	u32 dr_temp = 0;
	u32 sr_temp = 0xff, sr_temp_old = 0xff;
	while(1)
	{
		I2S_WAIT_RX(hi2s2);
		dr_temp = hi2s2.Instance->DR;
		sr_temp = hi2s2.Instance->SR & 0b100;
		if((sr_temp_old == sr_temp) & (sr_temp == 0b100)) {
			break;
		}
		sr_temp_old = sr_temp;

	}
	dr_temp = dr_temp;
}

inline void I2S_Wait_Trigger(int threshold)
{
	u8 ch;
	int temp = 0;
	int temp_old = 0;
	while(1){
		I2S_Read_Once_32b(&ch, &temp);
		//temp = temp>>8;
		if(ch){
			if(temp_old<threshold && temp>threshold){
				break;
			}
			temp_old = temp;
		}
	}
}

u8 I2S_Read_Once_32b(u8 *ch, int *ret)
{
	u32 temp_high, temp_low;
	u8 ch1 = 0, ch2= 0;
	I2S_WAIT_RX(hi2s2);
	ch1 =  (hi2s2.Instance->SR & 0b100);
	temp_high = hi2s2.Instance->DR;
	I2S_WAIT_RX(hi2s2);
	ch2 =  (hi2s2.Instance->SR & 0b100);
	temp_low = hi2s2.Instance->DR;
	if(ch1!=ch2)
	{
		temp_high = temp_low;
		ch1 = ch2;
		I2S_WAIT_RX(hi2s2);
		ch2 =  (hi2s2.Instance->SR & 0b100);
		temp_low = hi2s2.Instance->DR;
	}
	*ch = ch2;
	*ret = ((int) (temp_high<<16 | temp_low))>>8;
	return 1;

}

void I2S_DMA_Enable_On_Trig(I2S_HandleTypeDef *hi2s, uint16_t *pData, uint16_t Size)
{
	DMA_HandleTypeDef *hdma = hi2s->hdmarx;
	hi2s->pRxBuffPtr = pData;
    hi2s->RxXferSize = Size;
    hi2s->RxXferCount = Size;

	__HAL_DMA_DISABLE(hdma);
	hdma->DmaBaseAddress->IFCR = (DMA_ISR_GIF1 << hdma->ChannelIndex);
	hdma->Instance->CPAR = (uint32_t) &(hi2s->Instance->DR);
	hdma->Instance->CMAR = (uint32_t) pData;
	hdma->Instance->CNDTR = Size;
	I2S_Wait_Trigger(0);
	__HAL_DMA_ENABLE(hdma);

  /* Check if the I2S Rx request is already enabled */
  if (HAL_IS_BIT_CLR(hi2s->Instance->CR2, SPI_CR2_RXDMAEN))
  {
	/* Enable Rx DMA Request */
	SET_BIT(hi2s->Instance->CR2, SPI_CR2_RXDMAEN);
  }
}


//u8 I2S_Read_Once_32b_bad(u8 *ch, int *ret)
//{
//	u32 temp_high, temp_low;
//	u8 ch1 = 0, ch2= 0;
//	I2S_Wait_Rx();
//	ch1 =  (hi2s2.Instance->SR & 0b100);
//	temp_high = hi2s2.Instance->DR;
//	I2S_Wait_Rx();
//	ch2 =  (hi2s2.Instance->SR & 0b100);
//	temp_low = hi2s2.Instance->DR;
//	*ch = ch2;
//	if
//	*ret = ((int) (temp_low<<16 | temp_high))>>8;
//	return 1;
//
//}

/**
* @brief I2S MSP Initialization
* This function configures the hardware resources used in this example
* @param hi2s: I2S handle pointer
* @retval None
*/
void HAL_I2S_MspInit(I2S_HandleTypeDef* hi2s)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(hi2s->Instance==SPI2)
  {
  /* USER CODE BEGIN SPI2_MspInit 0 */

  /* USER CODE END SPI2_MspInit 0 */
    /* Peripheral clock en able */
    __HAL_RCC_SPI2_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    /**I2S2 GPIO Configuration
    PB12     ------> I2S2_WS
    PB13     ------> I2S2_CK
    PB15     ------> I2S2_SD
    PC6     ------> I2S2_MCK
    */
    GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* I2S2 DMA Init */
    /* SPI2_RX Init */
    hdma_spi2_rx.Instance = DMA1_Channel4;
    hdma_spi2_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_spi2_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_spi2_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_spi2_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_spi2_rx.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma_spi2_rx.Init.Mode = DMA_NORMAL;
    hdma_spi2_rx.Init.Priority = DMA_PRIORITY_VERY_HIGH;
    if (HAL_DMA_Init(&hdma_spi2_rx) != HAL_OK)
    {
      Error_Handler();
    }
    __HAL_DMA_ENABLE_IT(&hdma_spi2_rx, DMA_IT_TC);
    __HAL_LINKDMA(hi2s,hdmarx,hdma_spi2_rx);

    /* DMA interrupt init */
    /* DMA1_Channel4_IRQn interrupt configuration */
    HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);

    /* I2S2 interrupt Init */
    HAL_NVIC_SetPriority(SPI2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(SPI2_IRQn);
  /* USER CODE BEGIN SPI2_MspInit 1 */

  /* USER CODE END SPI2_MspInit 1 */
  }

}

/**
* @brief I2S MSP De-Initialization
* This function freeze the hardware resources used in this example
* @param hi2s: I2S handle pointer
* @retval None
*/
void HAL_I2S_MspDeInit(I2S_HandleTypeDef* hi2s)
{
  if(hi2s->Instance==SPI2)
  {
  /* USER CODE BEGIN SPI2_MspDeInit 0 */

  /* USER CODE END SPI2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI2_CLK_DISABLE();

    /**I2S2 GPIO Configuration
    PB12     ------> I2S2_WS
    PB13     ------> I2S2_CK
    PB15     ------> I2S2_SD
    PC6     ------> I2S2_MCK
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_15);

    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_6);

  /* USER CODE BEGIN SPI2_MspDeInit 1 */

  /* USER CODE END SPI2_MspDeInit 1 */
  }

}



/*
 * void I2S_Receive(void)

////	int frames_length = 128;
////	memset(i2s_data, 0, 32 * 256);
//	u16 data_in[2];
//	while(1){
//		HAL_I2S_Receive(&hi2s2, data_in, 2, 100);
//		frame = ((u32) data_in[0]<<16) | data_in[1];
//		printf("[%.4x %.4x] %.8x %d\r\n", data_in[0], data_in[1], (unsigned int) frame, (int) frame>>8);
//
//	}
	if(HAL_I2S_Receive_DMA(&hi2s2, (u16 *) i2s_data, 128)==HAL_OK){
		printf("Receive IT.\r\n");
	}
//	for(int i=0;i<128;i+=2)
//	{
////		u32 i2s_data_half =i2s_data[i];
////		frame = (i2s_data_half<<16) | i2s_data[i+1];
////		printf("0x%.8x %d\r\n", (unsigned int) frame, (int) frame>>8);
//		//printf("0x%.4x 0x%.4x\r\n", i2s_data[i], i2s_data[i+1]);
//		printf("%d %d\r\n", (short) i2s_data[i], (short) i2s_data[i+1]);
//	}
//	printf("\r\n");
}
 */

