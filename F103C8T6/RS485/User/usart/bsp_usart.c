#include "usart/bsp_usart.h"
#include "rs485/bsp_rs485.h"


UART_HandleTypeDef huart1;   // USART1句柄
UART_HandleTypeDef huart3;   // USART1句柄

/**
 * @brief 初始化USART1（波特率115200，8N1，双向通信）
 * @note 可用于printf重定向输出
 * @retval 无
 */
void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;                          // USART1外设
  huart1.Init.BaudRate = 115200;                     // 波特率设置
  huart1.Init.WordLength = UART_WORDLENGTH_8B;       // 8位数据位
  huart1.Init.StopBits = UART_STOPBITS_1;            // 1位停止位
  huart1.Init.Parity = UART_PARITY_NONE;             // 无奇偶校验
  huart1.Init.Mode = UART_MODE_TX_RX;                // 打开发送和接收
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;       // 无硬件流控
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;   // 16倍过采样

  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler(); // 初始化失败，进入错误处理函数
  }
}

/**
 * @brief USART1外设底层初始化（由HAL_UART_Init自动调用）
 * @param uartHandle: UART句柄
 * @retval 无
 */
void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance == USART1)
  {
    // 1. 使能USART1时钟
    __HAL_RCC_USART1_CLK_ENABLE();
    // 2. 使能GPIOA时钟（PA9、PA10）
    __HAL_RCC_GPIOA_CLK_ENABLE();

    // 3. 配置USART1_TX（PA9）为复用推挽输出，高速
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 4. 配置USART1_RX（PA10）为浮空输入
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }

  //区分是哪一路串口在调用 Msp 函数。
  if(uartHandle->Instance==USART3)
  {
    __HAL_RCC_USART3_CLK_ENABLE();        // 开启USART3外设时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();         // 开启GPIOB端口时钟

    GPIO_InitStruct.Pin = RS485_TX_Pin;                // PB10 发送引脚
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;            // 复用推挽输出
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;      // 引脚高速
    HAL_GPIO_Init(RS485_TX_GPIO_Port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = RS485_RX_Pin;                // PB11 接收引脚
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;            // 输入模式
    GPIO_InitStruct.Pull = GPIO_PULLUP;                // 改成上拉，抗干扰
    HAL_GPIO_Init(RS485_RX_GPIO_Port, &GPIO_InitStruct);

    HAL_NVIC_SetPriority(USART3_IRQn, 0, 0);   // 设置中断优先级
    HAL_NVIC_EnableIRQ(USART3_IRQn);           // 开启USART3中断
  }
}

/**
 * @brief UART MSP反初始化（释放资源）
 * @param uartHandle: UART句柄
 * @retval 无
 */
void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{
  if(uartHandle->Instance == USART1)
  {
    // 关闭外设时钟
    __HAL_RCC_USART1_CLK_DISABLE();
    // 释放GPIO引脚
    // PA9（USART1_TX）、PA10（USART1_RX）解除初始化
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9 | GPIO_PIN_10);
  }
}

// printf串口重定向
int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
	return ch;
}
