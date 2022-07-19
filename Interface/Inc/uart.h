#include "sys.h"
//
//UART_HandleTypeDef huart1;
//DMA_HandleTypeDef hdma_usart1_tx;

typedef void(*RxListenerCallback)(UART_HandleTypeDef *);
void USART1_UART_Init(void);
void useRxListener(RxListenerCallback callback);
void defaultRxCallback(UART_HandleTypeDef *uart);
