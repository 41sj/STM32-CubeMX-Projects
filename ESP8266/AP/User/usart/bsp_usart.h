#ifndef BSP_USART
#define BSP_USART

#include "main.h"

/******** UART 和 DMA 外部句柄声明 ********/
extern UART_HandleTypeDef huart1;        // 调试串口 UART1 句柄
extern UART_HandleTypeDef huart3;        // ESP8266 串口 UART3 句柄
extern DMA_HandleTypeDef hdma_usart3_rx;// USART3 RX DMA 句柄

/******** DEBUG 调试串口引脚宏定义 ********/
#define DEBUG_TX_Pin        GPIO_PIN_9
#define DEBUG_TX_GPIO_Port  GPIOA
#define DEBUG_RX_Pin        GPIO_PIN_10
#define DEBUG_RX_GPIO_Port  GPIOA

/******** ESP8266 引脚宏定义 ********/
#define ESP8266_TX_Pin        GPIO_PIN_10
#define ESP8266_TX_GPIO_Port  GPIOB
#define ESP8266_RX_Pin        GPIO_PIN_11
#define ESP8266_RX_GPIO_Port  GPIOB

/************ 函数声明 ************/
void ESP8266_RX_DMA_Init(void);
void Debug_UART_Init(void);
void ESP8266_UART_Init(void);

#endif /* BSP_USART */
