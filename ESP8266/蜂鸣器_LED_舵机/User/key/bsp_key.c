#include "key/bsp_key.h"

/**
 * @brief 按键 KEY 初始化函数
 * @note 完成 KEY1/KEY2 按键输入引脚的配置
 * @param None
 * @retval None
 */
void KEY_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};  // 定义GPIO初始化结构体，并清零

  /* GPIO端口时钟使能 */
  __HAL_RCC_GPIOC_CLK_ENABLE();    // 使能GPIOC时钟
  __HAL_RCC_GPIOD_CLK_ENABLE();    // 使能GPIOD时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();    // 使能GPIOA时钟
  __HAL_RCC_GPIOB_CLK_ENABLE();    // 使能GPIOB时钟

  /* 配置KEY2引脚 */
  GPIO_InitStruct.Pin = KEY2_Pin;                // 选择KEY2引脚
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;        // 配置为输入模式
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;          // 配置下拉电阻，默认电平为低
  HAL_GPIO_Init(KEY2_GPIO_Port, &GPIO_InitStruct); // 初始化KEY2对应端口

  /* 配置KEY1引脚 */
  GPIO_InitStruct.Pin = KEY1_Pin;                // 选择KEY1引脚
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;        // 配置为输入模式
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;          // 配置下拉电阻，默认电平为低
  HAL_GPIO_Init(KEY1_GPIO_Port, &GPIO_InitStruct); // 初始化KEY1对应端口
}
