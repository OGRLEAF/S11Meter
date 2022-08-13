#include "sys.h"
#define USART1_DMA_TX_EN 0
#define USART1_DMA_RX_EN 1

//
//UART_HandleTypeDef huart1;
//DMA_HandleTypeDef hdma_usart1_tx;

typedef void(*RxListenerCallback)(UART_HandleTypeDef *);
void USART1_UART_Init(void);
void USART2_UART_Init(void);
void USART3_UART_Init(void);
void useRxListener(RxListenerCallback callback);
void defaultRxCallback(UART_HandleTypeDef *uart);
