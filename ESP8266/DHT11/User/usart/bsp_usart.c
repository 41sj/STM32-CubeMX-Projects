#include "usart/bsp_usart.h"


UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_rx;


// DMA 初始化函数
void ESP8266_RX_DMA_Init(void)
{
  __HAL_RCC_DMA1_CLK_ENABLE();   // 开启 DMA1 时钟

  // DMA1 通道3 中断配置（USART3_RX 使用这个通道）
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
}

// USART1 初始化，调试串口
void Debug_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;        // 波特率 115200
  huart1.Init.WordLength = UART_WORDLENGTH_8B; // 8 位数据位
  huart1.Init.StopBits = UART_STOPBITS_1;       // 1 位停止位
  huart1.Init.Parity = UART_PARITY_NONE;       // 无校验
  huart1.Init.Mode = UART_MODE_TX_RX;          // 收发都开启
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE; // 无硬件流控
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

// USART3 初始化，对接 ESP8266，开启 RX DMA
void ESP8266_UART_Init(void)
{
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
}

// 底层硬件初始化：时钟、GPIO、DMA、NVIC
void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(uartHandle->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_ENABLE();   // 开启 USART1 时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();    // 开启 GPIOA 时钟

    // PA9 TX 复用推挽输出
    GPIO_InitStruct.Pin = DEBUG_TX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DEBUG_TX_GPIO_Port, &GPIO_InitStruct);

    // PA10 RX 输入
    GPIO_InitStruct.Pin = DEBUG_RX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DEBUG_RX_GPIO_Port, &GPIO_InitStruct);

    // 开启 USART1 串口中断
    HAL_NVIC_SetPriority(USART1_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  }
  else if(uartHandle->Instance == USART3)
  {
    __HAL_RCC_USART3_CLK_ENABLE();   // 开启 USART3 时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();    // 开启 GPIOB 时钟

    // PB10 TX 复用推挽输出
    GPIO_InitStruct.Pin = ESP8266_TX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(ESP8266_TX_GPIO_Port, &GPIO_InitStruct);

    // PB11 RX 输入
    GPIO_InitStruct.Pin = ESP8266_RX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(ESP8266_RX_GPIO_Port, &GPIO_InitStruct);

    // 配置 USART3_RX DMA
    hdma_usart3_rx.Instance = DMA1_Channel3;
    hdma_usart3_rx.Init.Direction = DMA_PERIPH_TO_MEMORY; // 外设 → 内存
    hdma_usart3_rx.Init.PeriphInc = DMA_PINC_DISABLE;     // 外设地址不递增
    hdma_usart3_rx.Init.MemInc = DMA_MINC_ENABLE;         // 内存地址自动递增
    hdma_usart3_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart3_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart3_rx.Init.Mode = DMA_NORMAL;                 // 普通模式（非循环）
    hdma_usart3_rx.Init.Priority = DMA_PRIORITY_LOW;
    if (HAL_DMA_Init(&hdma_usart3_rx) != HAL_OK)
    {
      Error_Handler();
    }
    __HAL_LINKDMA(uartHandle, hdmarx, hdma_usart3_rx); // 串口和 DMA 绑定

    // 开启 USART3 串口中断（空闲中断/错误中断会用到）
    HAL_NVIC_SetPriority(USART3_IRQn, 4, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
  }
}

// 反初始化，释放资源
void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{
  if(uartHandle->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOA, DEBUG_TX_Pin | DEBUG_RX_Pin);
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  }
  else if(uartHandle->Instance == USART3)
  {
    __HAL_RCC_USART3_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOB, ESP8266_TX_Pin | ESP8266_RX_Pin);
    HAL_DMA_DeInit(uartHandle->hdmarx);
    HAL_NVIC_DisableIRQ(USART3_IRQn);
  }
}


// printf串口重定向
int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
	return ch;
}
