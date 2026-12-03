#include "spi/bsp_spi.h"

SPI_HandleTypeDef hspi1;

// SPI1初始化，适配W25Q64
void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;                // 配置为主机
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;      // 全双工收发
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;          // 单次传输8位数据
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;        // 时钟空闲电平为低
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;            // 第一个时钟沿采样
  hspi1.Init.NSS = SPI_NSS_SOFT;                    // 软件控制片选
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4; // 时钟4分频
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;           // 高位先发送
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;           // 关闭TI同步模式
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE; // 关闭CRC校验
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

// SPI引脚与时钟底层初始化
void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI1)
  {
    __HAL_RCC_SPI1_CLK_ENABLE();         // 开启SPI1时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();        // 开启GPIOA时钟

    // PA5 SCK、PA7 MOSI 复用推挽输出
    GPIO_InitStruct.Pin = FLASH_SCK_Pin|FLASH_MOSI_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PA6 MISO 配置为输入
    GPIO_InitStruct.Pin = FLASH_MISO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(FLASH_MISO_GPIO_Port, &GPIO_InitStruct);
  }
}

// SPI引脚与时钟反初始化
void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{
  if(spiHandle->Instance==SPI1)
  {
    __HAL_RCC_SPI1_CLK_DISABLE();  // 关闭SPI1时钟
    HAL_GPIO_DeInit(GPIOA, FLASH_SCK_Pin|FLASH_MISO_Pin|FLASH_MOSI_Pin);
  }
}