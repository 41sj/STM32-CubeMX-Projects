#include "spi/bsp_spi.h"

SPI_HandleTypeDef hspi1;

/**
 * @brief  SPI1主机初始化
 * @note   适配BMP280，SPI模式0，软件NSS（自己控制片选GPIO）
 */
void MX_SPI1_Init(void)
{
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;               // 主机模式
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;     // 双线全双工：MOSI+MISO
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;         // 一次传输8bit
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;       // CPOL=0：空闲时SCK低电平
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;           // CPHA=0：第一个边沿采样 → Mode0
    hspi1.Init.NSS = SPI_NSS_SOFT;                   // 软件片选：不用硬件NSS，自己控制CS引脚
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4; // 波特率 = APB2 /4
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;          // 高位先发（BMP280要求MSB）
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;           // 关闭TI模式
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE; // 关闭CRC校验
    hspi1.Init.CRCPolynomial = 10;

    if (HAL_SPI_Init(&hspi1) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * @brief  SPI底层硬件初始化（时钟、GPIO）
 * @note   PA5=SCK  PA6=MISO  PA7=MOSI
 */
void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    if(spiHandle->Instance == SPI1)
    {
        __HAL_RCC_SPI1_CLK_ENABLE();    // 开启SPI1时钟
        __HAL_RCC_GPIOA_CLK_ENABLE();   // 开启GPIOA时钟

        // SCK、MOSI：复用推挽输出
        GPIO_InitStruct.Pin = BMP280_SCK_Pin | BMP280_MOSI_Pin;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        // MISO：输入（BMP280输出给单片机）
        GPIO_InitStruct.Pin = BMP280_MISO_Pin;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(BMP280_MISO_GPIO_Port, &GPIO_InitStruct);
    }
}

/**
 * @brief  SPI底层反初始化，关闭时钟、释放GPIO
 */
void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{
    if(spiHandle->Instance == SPI1)
    {
        __HAL_RCC_SPI1_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOA, BMP280_SCK_Pin | BMP280_MISO_Pin | BMP280_MOSI_Pin);
    }
}