/**
  ******************************************************************************
  * @file    vl53l0x_i2c_rw.h
  * @brief   VL53L0X 平台层 I2C 读写接口声明
  ******************************************************************************
  *  下面这 8 个函数由 vl53l0x_i2c_rw.c 实现，被 vl53l0x_platform.c 调用。
  *
  *  参数约定：
  *    address  8 位设备地址（0x52，即 7 位地址 0x29 左移一位）
  *    index    VL53L0X 内部寄存器编号（0x00 ~ 0xFF）
  *    pdata    数据缓冲区指针（读操作时是输出，写操作时是输入）
  *    count    字节数（多字节读写时使用）
  *
  *  返回值：0 = 成功，非 0 = 失败（无应答 / 总线忙 / 超时）
  *
  *  注意：16 位和 32 位数据在 VL53L0X 内部按【大端】存放，高字节在前。
  ******************************************************************************
  */

#ifndef __VL53L0X_I2C_RW_H
#define __VL53L0X_I2C_RW_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*------------------------------------------------------------------------------
 *  连续读写多个字节（基础函数，其余 6 个最终都会调用它们）
 *----------------------------------------------------------------------------*/
int32_t VL53L0X_write_multi(uint8_t address, uint8_t index, uint8_t *pdata, int32_t count);
int32_t VL53L0X_read_multi (uint8_t address, uint8_t index, uint8_t *pdata, int32_t count);

/*------------------------------------------------------------------------------
 *  读写 1 个字节
 *----------------------------------------------------------------------------*/
int32_t VL53L0X_write_byte(uint8_t address, uint8_t index, uint8_t  data);
int32_t VL53L0X_read_byte (uint8_t address, uint8_t index, uint8_t *pdata);

/*------------------------------------------------------------------------------
 *  读写 16 位数据（大端：高字节先发）
 *----------------------------------------------------------------------------*/
int32_t VL53L0X_write_word(uint8_t address, uint8_t index, uint16_t  data);
int32_t VL53L0X_read_word (uint8_t address, uint8_t index, uint16_t *pdata);

/*------------------------------------------------------------------------------
 *  读写 32 位数据（大端：高字节先发）
 *----------------------------------------------------------------------------*/
int32_t VL53L0X_write_dword(uint8_t address, uint8_t index, uint32_t  data);
int32_t VL53L0X_read_dword (uint8_t address, uint8_t index, uint32_t *pdata);

#ifdef __cplusplus
}
#endif

#endif /* __VL53L0X_I2C_RW_H */
