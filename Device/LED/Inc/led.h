#include "sys.h"

#define LED_ON HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15,GPIO_PIN_RESET);
#define LED_OFF HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15,GPIO_PIN_SET);

void LED_Init(void);
void LED_GPIO_Init(void);
