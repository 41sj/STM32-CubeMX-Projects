#include "i2c/bsp_i2c.h"                // 引入I2C驱动头文件

I2C_HandleTypeDef hi2c1;                // 定义I2C1句柄，保存I2C外设所有配置信息

void MX_I2C1_Init(void)                 // I2C1初始化函数
{
  hi2c1.Instance = I2C1;                // 指定使用I2C1外设
  hi2c1.Init.ClockSpeed = 400000;       // 设置I2C通信时钟速度400KHz（高速模式）
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2; // I2C时钟占空比：Tlow/Thigh = 2
  hi2c1.Init.OwnAddress1 = 0;           // 自身从机地址1，主机模式填0即可
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT; // 使用7位从机地址模式
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE; // 关闭双地址模式
  hi2c1.Init.OwnAddress2 = 0;           // 自身从机地址2，关闭双地址时无效
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE; // 关闭广播呼叫模式
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;     // 允许从机拉低时钟拉伸信号
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)   // 调用HAL库I2C初始化函数，判断是否成功
  {
    Error_Handler();                    // 初始化失败，进入错误处理函数
  }
}

void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle) // I2C底层硬件初始化回调（GPIO、时钟）
{
  GPIO_InitTypeDef GPIO_InitStruct = {0}; // 定义GPIO初始化结构体，清零
  if(i2cHandle->Instance==I2C1)         // 判断当前是I2C1外设
  {
    __HAL_RCC_GPIOB_CLK_ENABLE();        // 使能GPIOB端口时钟（PB6 PB7）
    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7; // 选择PB6、PB7引脚
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;      // 复用开漏输出模式（I2C必须开漏）
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;// GPIO速度等级：高速
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);      // 把配置写入GPIOB寄存器

    __HAL_RCC_I2C1_CLK_ENABLE();         // 使能I2C1外设时钟
  }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle) // I2C底层反初始化回调，释放硬件
{
  if(i2cHandle->Instance==I2C1)         // 判断当前是I2C1外设
  {
    __HAL_RCC_I2C1_CLK_DISABLE();        // 关闭I2C1外设时钟
    /**I2C1 GPIO Configuration
    PB6     ------> I2C1_SCL
    PB7     ------> I2C1_SDA
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6);  // 复位PB6引脚配置
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);  // 复位PB7引脚配置
  }
}
