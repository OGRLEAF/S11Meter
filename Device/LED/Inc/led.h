#include "sys.h"

//#define LED_ON HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15,GPIO_PIN_RESET);
//#define LED_OFF HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15,GPIO_PIN_SET);

#define LED_OFF GPIOA->BSRR = GPIO_PIN_15;
#define LED_ON GPIOA->BSRR = (uint32_t)GPIO_PIN_15<<16u;


void LED_Init(void);
void LED_GPIO_Init(void);
