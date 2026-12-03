#include "bsp_i2c_mpu6050.h"
#include "i2c/bsp_i2c.h"
#include "led/bsp_led.h"

uint8_t mpu6050_int_flag = 0; // MPU6050中断标志位

void MPU6050_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO端口时钟使能 */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* 配置GPIO引脚初始输出电平 */
  HAL_GPIO_WritePin(MPU6050_AD0_PIN_GPIO_Port, MPU6050_AD0_PIN_Pin,
                    GPIO_PIN_RESET);

  /* 配置GPIO引脚：MPU6050_INT中断引脚 */
  GPIO_InitStruct.Pin = MPU6050_INT_PIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING; // 外部中断，下降沿触发
  GPIO_InitStruct.Pull = GPIO_NOPULL;          // 无上下拉（浮空）
  HAL_GPIO_Init(MPU6050_INT_PIN_GPIO_Port, &GPIO_InitStruct);

  /* 配置GPIO引脚：MPU6050_AD0地址选择引脚 */
  GPIO_InitStruct.Pin = MPU6050_AD0_PIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;  // 推挽输出
  GPIO_InitStruct.Pull = GPIO_NOPULL;          // 无上下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // 低速模式
  HAL_GPIO_Init(MPU6050_AD0_PIN_GPIO_Port, &GPIO_InitStruct);

  /* EXTI外部中断NVIC配置 */
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 5, 0); // 设置中断抢占优先级5，子优先级0
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);         // 使能EXTI9~5中断通道
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == MPU6050_INT_PIN_Pin) {
    // 在这里处理MPU6050的中断事件
    mpu6050_int_flag = 1; // 设置中断标志位
    R_LED_TOGGLE();       // 触发中断时切换红灯状态
  }
}

// I2C 的从机地址是 7 位，HAL 库的 I2C 函数要求把 7
// 位地址放到【bit7~bit1】，最低 bit0 用来做读写标记位，所以要左移 1 位。
HAL_StatusTypeDef MPU6050_WriteReg(uint8_t write_addr, uint8_t byte) {
  uint8_t data[2];
  data[0] = write_addr;
  data[1] = byte;
  //HAL_I2C_Master_Transmit(hi2c, 从机地址, 缓冲区, 发送字节数, 超时ms)
  if (HAL_I2C_Master_Transmit(&hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, data, 2,
                              100) == HAL_OK) {
    return HAL_OK;
  } else {
    return HAL_ERROR;
  }
}
uint8_t MPU6050_ReadReg(uint8_t read_addr) {
  uint8_t data;
  // 第一步：发送要读取的起始寄存器地址（带停止信号）
  if (HAL_I2C_Master_Transmit(&hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, &read_addr,
                              1, 100) == HAL_OK) {
    // 第二步：接收字节数据
    if (HAL_I2C_Master_Receive(&hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, &data, 1,
                               100) == HAL_OK) {
      return data;
    }
  }
  return 0; // 返回0表示读取失败
}

HAL_StatusTypeDef MPU6050_ReadBuffer(uint8_t read_addr, uint8_t *buffer,
                                     uint16_t len) {
  if (HAL_I2C_Master_Transmit(&hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, &read_addr,
                              1, 100) == HAL_OK) {
    if (HAL_I2C_Master_Receive(&hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, buffer,
                               len, 100) == HAL_OK) {
      return HAL_OK;
    }
  }
  return HAL_ERROR;
}
HAL_StatusTypeDef MPU6050_WriteBuffer(uint8_t write_addr, uint8_t *buffer,
                                      uint16_t len) {
  uint8_t *data = (uint8_t *)malloc(len + 1); // 分配内存空间
  if (data == NULL) {
    return HAL_ERROR; // 内存分配失败
  }
  data[0] = write_addr;          // 将寄存器地址放在第一个字节
  memcpy(&data[1], buffer, len); // 将要写入的数据复制到后续字节
  HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(
      &hi2c2, MPU6050_AD0D_SLAVER_ARRD << 1, data, len + 1, 100);
  free(data); // 释放内存空间
  return status;
}

uint8_t MPU6050_ReadID(void) { 
  return MPU6050_ReadReg(MPU6050_REG_WHO_AM_I);
 }
void MPU6050_ClearInterrupt(void) {
  // 必须读 INT_STATUS(0x3A) 才能清掉中断锁存；
  // 读 INT_ENABLE(0x38) 只是把使能配置读回来，INT 会一直低，再也等不到下降沿
  MPU6050_ReadReg(MPU6050_REG_INT_STATUS);
}

void MPU6050_Init(void) {
  uint8_t id = 0;

  // 1. 唤醒 MPU6050
  HAL_Delay(500);                    // 等待芯片稳定
  MX_I2C2_Init();                         // 初始化 I2C 外设
  MPU6050_GPIO_Init();               // 初始化 MPU6050 的 GPIO 引脚

  // 兼容芯片：0x68=MPU6050，0x70=MPU6500，0x71=MPU9250
  id = MPU6050_ReadID();
  while (id != 0x68 && id != 0x70 && id != 0x71) { // 检查芯片 ID 是否正确
    printf("未检测到MPU6050，请检查连接！(ID=0x%02X)\r\n", id);
    HAL_Delay(500);
    id = MPU6050_ReadID();
  }
  printf("检测到芯片 ID: 0x%02X\r\n", id);
MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1,
                   0x00); // 唤醒 MPU6050，清除睡眠位

  // 2. 配置采样率分频器（可选）
  MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV,
                   0x07); // 设置采样率为 1kHz / (1 + 7) = 125Hz

  // 3. 配置低通滤波器（DLPF）
  MPU6050_WriteReg(MPU6050_REG_CONFIG,
                   MPU6050_DLPF_6); // 设置低通滤波器为 DLPF_6（带宽5Hz）

  // 4. 配置陀螺仪量程
  MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG,
                   MPU6050_GYRO_FS_2000); // 设置陀螺仪量程为 ±2000 °/s

  // 5. 配置加速度计量程
  MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00); // 设置加速度计量程为 ±2g

  // 6. 配置中断引脚和中断使能（可选）
  MPU6050_WriteReg(MPU6050_REG_INT_PIN_CFG,
                   0xA0); // 中断引脚配置，推挽输出，低电平有效，读取清除标志位
  MPU6050_WriteReg(MPU6050_REG_INT_ENABLE, 0x01); // 启用数据准备就绪中断
  MPU6050_ClearInterrupt(); // 清除中断标志位
}

void MPU6050_ReadAcc(short *accel_data) {
  uint8_t buffer[6];
  if (MPU6050_ReadBuffer(MPU6050_REG_ACCEL_XOUT_H, buffer, 6) == HAL_OK) {
    // 将读取到的加速度数据转换为 16 位有符号整数
    accel_data[0] = (int16_t)((buffer[0] << 8) | buffer[1]);
    accel_data[1] = (int16_t)((buffer[2] << 8) | buffer[3]);
    accel_data[2] = (int16_t)((buffer[4] << 8) | buffer[5]);
  }
}
void MPU6050_ReadGyro(short *gyro_data) {
  uint8_t buffer[6];
  if (MPU6050_ReadBuffer(MPU6050_REG_GYRO_XOUT_H, buffer, 6) == HAL_OK) {
    // 将读取到的陀螺仪数据转换为 16 位有符号整数
    gyro_data[0] = (int16_t)((buffer[0] << 8) | buffer[1]);
    gyro_data[1] = (int16_t)((buffer[2] << 8) | buffer[3]);
    gyro_data[2] = (int16_t)((buffer[4] << 8) | buffer[5]);
  }
}
void MPU6050_ReadTemp(short *temp_data) {
  uint8_t buffer[2];
  if (MPU6050_ReadBuffer(MPU6050_REG_TEMP_OUT_H, buffer, 2) == HAL_OK) {
    // 将读取到的温度数据转换为 16 位有符号整数
    *temp_data = (int16_t)((buffer[0] << 8) | buffer[1]);
  }
}
void MPU6050_ReturnTemp(float *temp_celsius) {
  short temp_raw;
  MPU6050_ReadTemp(&temp_raw);
  *temp_celsius = (temp_raw / 340.0f) + 36.53f; // 转换为摄氏度
}