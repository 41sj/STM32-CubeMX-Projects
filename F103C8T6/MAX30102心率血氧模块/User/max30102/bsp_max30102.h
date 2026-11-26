#ifndef __BSP_MAX30102_H
#define __BSP_MAX30102_H

#include "main.h"

//MAX30102 中断引脚定义
#define MAX30102_INT_Pin        GPIO_PIN_8
#define MAX30102_INT_GPIO_Port  GPIOB

#define MAX30102_SLAVE_ADDR  (0x57)    //7位从机地址
#define MAX30102_WRITE_ADDR    (MAX30102_SLAVE_ADDR << 1)      // 8位写地址 0xAE，仅IsDeviceReady用
#define MAX30102_READ_ADDR     ((MAX30102_SLAVE_ADDR << 1) | 0x01) // 8位读地址 0xAF

/* MAX30102寄存器地址及相关宏定义 */
#define INTERRUPT_STATUS1        0x00    // 中断状态寄存器1地址
#define INTERRUPT_STATUS2        0x01    // 中断状态寄存器2地址
#define INTERRUPT_ENABLE1       0x02    // 中断使能寄存器1地址
#define INTERRUPT_ENABLE2       0x03    // 中断使能寄存器2地址

#define FIFO_WR_POINTER         0x04    // FIFO写指针寄存器
#define FIFO_OV_COUNTER         0x05    // FIFO溢出计数寄存器
#define FIFO_RD_POINTER         0x06    // FIFO读指针寄存器
#define FIFO_DATA               0x07    // FIFO数据寄存器

#define FIFO_CONFIGURATION      0x08    // FIFO配置寄存器
#define MODE_CONFIGURATION      0x09    // 模式配置寄存器
#define SPO2_CONFIGURATION      0x0A    // 血氧配置寄存器
#define LED1_PULSE_AMPLITUDE    0x0C    // LED1脉冲幅度设置寄存器
#define LED2_PULSE_AMPLITUDE    0x0D    // LED2脉冲幅度设置寄存器

#define MULTILED1_MODE          0x11    // 多LED模式1寄存器
#define MULTILED2_MODE          0x12    // 多LED模式2寄存器

#define TEMPERATURE_INTEGER     0x1F    // 温度整数寄存器
#define TEMPERATURE_FRACTION    0x20    // 温度小数寄存器
#define TEMPERATURE_CONFIG      0x21    // 温度配置寄存器

#define VERSION_ID      0xFE    // 版本号寄存器
#define PART_ID         0xFF    // 芯片ID寄存器

extern uint8_t max30102_int_flag;


/************ 函数声明 ************/
void MAX30102_INT_Init(void);
ErrorStatus MAX30102_CheckDevice(void);
ErrorStatus MAX30102_WriteByte(uint8_t reg, uint8_t data);
ErrorStatus MAX30102_WriteBuffer(uint8_t reg, uint8_t *buffer, uint16_t len);
ErrorStatus MAX30102_ReadBuffer( uint8_t addr, uint8_t *rbuffer, uint16_t len);
void MAX30102_Init(void);
void MAX30102_fifo_read(float *output_data);
uint16_t MAX30102_getHeartRate(float *input_data, uint16_t cache_nums);
float MAX30102_getSpO2(float *ir_input_data, float *red_input_data, uint16_t cache_nums);


#endif /* BSP_I2C_MAX30102_H */
