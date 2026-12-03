#ifndef BSP_SPI
#define BSP_SPI

#include "main.h"


#define BMP280_SCK_Pin GPIO_PIN_5
#define BMP280_SCK_GPIO_Port GPIOA
#define BMP280_MISO_Pin GPIO_PIN_6
#define BMP280_MISO_GPIO_Port GPIOA
#define BMP280_MOSI_Pin GPIO_PIN_7
#define BMP280_MOSI_GPIO_Port GPIOA

extern SPI_HandleTypeDef hspi1;

void MX_SPI1_Init(void);
void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle);
void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle);



#endif /* BSP_SPI */
