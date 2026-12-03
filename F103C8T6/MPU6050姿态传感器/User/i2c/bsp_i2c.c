#include "i2c/bsp_i2c.h"

I2C_HandleTypeDef hi2c2;   // I2C2句柄，存放外设配置

// I2C2初始化函数
void MX_I2C2_Init(void)
{
  hi2c2.Instance = I2C2;                     // 指定外设为I2C2
  hi2c2.Init.ClockSpeed = 400000;           // I2C速度400KHz（高速模式）
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;    // 时钟占空比 2:1
  hi2c2.Init.OwnAddress1 = 0;                // 本机地址不用（作为主机）
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; // 7位从机地址
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; // 关闭双地址
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE; // 关闭广播呼叫
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;     // 允许时钟拉伸

  if (HAL_I2C_Init(&hi2c2) != HAL_OK)        // 初始化I2C外设
  {
    Error_Handler();                         // 初始化失败进入错误处理
  }
}

// MSP底层初始化：GPIO、时钟（HAL库自动回调）
void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(i2cHandle->Instance == I2C2)
  {
    __HAL_RCC_GPIOB_CLK_ENABLE();            // 开启GPIOB时钟
    // PB10=SCL，PB11=SDA，复用开漏输出（I2C标准）
    GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;  // 复用开漏
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    __HAL_RCC_I2C2_CLK_ENABLE();             // 开启I2C2外设时钟
  }
}

// MSP反初始化：关闭时钟、释放引脚
void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{
  if(i2cHandle->Instance == I2C2)
  {
    __HAL_RCC_I2C2_CLK_DISABLE();            // 关闭I2C2时钟
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_10);     // 释放SCL引脚
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_11);     // 释放SDA引脚
  }
}
