/**
  ******************************************************************************
  * @file    vl53l0x_i2c_rw.c
  * @brief   VL53L0X 平台适配层：把 ST 官方 API 的读写请求翻译成 STM32 的 HAL I2C 操作
  ******************************************************************************
  *
  * 【为什么需要这个文件】
  *   ST 官方的 vl53l0x_api.c 只关心"往某个寄存器写一个字节"或"读两个字"，
  *   它不关心底下是 I2C、SPI 还是别的东西，于是把这层抽象成 8 个函数：
  *       write_multi / read_multi          一次读写多个字节
  *       write_byte  / read_byte           一次读写 1 个字节
  *       write_word  / read_word           一次读写 2 个字节（16 位）
  *       write_dword / read_dword          一次读写 4 个字节（32 位）
  *   这 8 个函数由用户按自己的硬件去实现 —— 就是本文件。
  *
  * 【调用链】
  *   vl53l0x_api.c  ->  vl53l0x_platform.c  ->  本文件的 8 个函数
  *                  ->  HAL_I2C_Mem_Write / HAL_I2C_Mem_Read  ->  硬件 I2C2
  *
  * 【四个关键点，看代码前先记住】
  *   1. address：8 位地址，0x52 = 7 位地址 0x29 左移一位。
  *      ST 的 API 内部传的就是 0x52，而 HAL 也直接收 8 位地址，所以原样透传，不要再移位。
  *   2. index：VL53L0X 内部的寄存器编号（0x00~0xFF），
  *      对应 HAL 的"存储器地址"参数，用 I2C_MEMADD_SIZE_8BIT（8 位地址模式）。
  *   3. 16/32 位数据在 VL53L0X 里是【大端】存放：高字节在前。
  *      写的时候先发高字节；读的时候把第一个字节当高 8 位拼回去。
  *   4. 返回值遵循 ST 的约定：0 = 成功，非 0 = 失败（这里失败统一返回 1）。
  ******************************************************************************
  */

#include "vl53l0x_i2c_rw.h"
#include "vl53l0x_i2c_platform.h"
#include "main.h"

/* I2C2 的句柄，定义在 User/i2c/bsp_i2c.c 里（CubeMX 生成的那种也不影响） */
extern I2C_HandleTypeDef hi2c2;

/* 单次 I2C 传输的超时时间，单位 ms。100ms 对 400kHz 来说非常宽松了 */
#define VL53L0X_I2C_TIMEOUT   100U

/*==============================================================================
 *  一、基础读写：multi（其余 6 个函数最终都会调到这里）
 *============================================================================*/

/**
  * @brief  连续写多个字节到 VL53L0X 的某个寄存器
  * @param  address 8 位设备地址（0x52）
  * @param  index   起始寄存器编号
  * @param  pdata   要写的数据缓冲区
  * @param  count   要写的字节数
  * @retval 0 成功，1 失败
  *
  * 时序（HAL 自动完成）：
  *   START -> 地址+W -> 寄存器号 -> 数据0 -> 数据1 -> ... -> STOP
  *
  * 对应 I2C 术语：这是"写寄存器 + 连续写 N 字节"的标准操作，
  * 而 VL53L0X 的寄存器地址会自动 +1，所以一次能写一片连续的寄存器。
  */
int32_t VL53L0X_write_multi(uint8_t address, uint8_t index, uint8_t *pdata, int32_t count)
{
    if (HAL_I2C_Mem_Write(&hi2c2,
                          (uint16_t)address,          /* 设备地址（8 位） */
                          (uint16_t)index,            /* 寄存器编号 */
                          I2C_MEMADD_SIZE_8BIT,       /* 寄存器地址是 8 位 */
                          pdata,                      /* 数据缓冲区 */
                          (uint16_t)count,            /* 字节数 */
                          VL53L0X_I2C_TIMEOUT) != HAL_OK)
    {
        return 1;                                     /* 失败（无应答/总线忙/超时） */
    }
    return 0;                                         /* 成功 */
}

/**
  * @brief  从 VL53L0X 的某个寄存器开始连续读多个字节
  * @param  address 8 位设备地址（0x52）
  * @param  index   起始寄存器编号
  * @param  pdata   读回来的数据存放处
  * @param  count   要读的字节数
  * @retval 0 成功，1 失败
  *
  * 时序（HAL 自动完成）：
  *   START -> 地址+W -> 寄存器号 -> RESTART -> 地址+R -> 数据0..数据N -> STOP
  *
  * 这就是 I2C 的"写地址再读数据"（重复起始），
  * 也是所有 I2C 传感器读寄存器的通用方式。
  */
int32_t VL53L0X_read_multi(uint8_t address, uint8_t index, uint8_t *pdata, int32_t count)
{
    if (HAL_I2C_Mem_Read(&hi2c2,
                         (uint16_t)address,
                         (uint16_t)index,
                         I2C_MEMADD_SIZE_8BIT,
                         pdata,
                         (uint16_t)count,
                         VL53L0X_I2C_TIMEOUT) != HAL_OK)
    {
        return 1;
    }
    return 0;
}

/*==============================================================================
 *  二、字节级读写：1 个字节，直接复用 multi
 *============================================================================*/

/**
  * @brief  往一个寄存器写 1 个字节
  * @note   地址连续自增没关系，写 1 个字节不会影响别的寄存器。
  *         传 &data 是因为 multi 要的是指针，取这个局部变量的地址即可。
  */
int32_t VL53L0X_write_byte(uint8_t address, uint8_t index, uint8_t data)
{
    return VL53L0X_write_multi(address, index, &data, 1);
}

/**
  * @brief  从一个寄存器读 1 个字节
  * @note   读 1 个字节，不需要拼装，直接交给 multi。
  */
int32_t VL53L0X_read_byte(uint8_t address, uint8_t index, uint8_t *pdata)
{
    return VL53L0X_read_multi(address, index, pdata, 1);
}

/*==============================================================================
 *  三、16 位读写：2 个字节，注意是【大端】
 *============================================================================*/

/**
  * @brief  往一个寄存器写 16 位数据
  * @param  data 要写的值，例如 0x1234
  *
  * 大端拆包（高字节先发）：
  *   buf[0] = 0x12   (data >> 8)
  *   buf[1] = 0x34   (data & 0xFF)
  * 总线上依次出现 0x12、0x34 —— 和 VL53L0X 内部的存放顺序一致。
  */
int32_t VL53L0X_write_word(uint8_t address, uint8_t index, uint16_t data)
{
    uint8_t buf[2];

    buf[0] = (uint8_t)(data >> 8);      /* 高字节 */
    buf[1] = (uint8_t)(data & 0xFF);    /* 低字节 */

    return VL53L0X_write_multi(address, index, buf, 2);
}

/**
  * @brief  从一个寄存器读 16 位数据
  * @param  pdata 读到的值放这里，例如 0x1234
  *
  * 大端拼包（先读到的是高字节）：
  *   *pdata = (buf[0] << 8) | buf[1]
  *          = (0x12 << 8) | 0x34 = 0x1234
  *
  * 注意：即使传输失败也先把拼好的值写回去（可能是无效数据），
  *       但返回值 status 会告诉调用者这次到底成不成功，ST 的 API 只认返回值。
  */
int32_t VL53L0X_read_word(uint8_t address, uint8_t index, uint16_t *pdata)
{
    uint8_t buf[2] = {0};
    int32_t status = VL53L0X_read_multi(address, index, buf, 2);

    *pdata = ((uint16_t)buf[0] << 8) | (uint16_t)buf[1];

    return status;
}

/*==============================================================================
 *  四、32 位读写：4 个字节，同样是大端
 *============================================================================*/

/**
  * @brief  往一个寄存器写 32 位数据
  * @param  data 要写的值，例如 0x12345678
  *
  * 大端拆包：
  *   buf[0] = 0x12   (data >> 24)
  *   buf[1] = 0x34   (data >> 16)
  *   buf[2] = 0x56   (data >> 8)
  *   buf[3] = 0x78   (data)
  */
int32_t VL53L0X_write_dword(uint8_t address, uint8_t index, uint32_t data)
{
    uint8_t buf[4];

    buf[0] = (uint8_t)(data >> 24);
    buf[1] = (uint8_t)(data >> 16);
    buf[2] = (uint8_t)(data >> 8);
    buf[3] = (uint8_t)(data);

    return VL53L0X_write_multi(address, index, buf, 4);
}

/**
  * @brief  从一个寄存器读 32 位数据
  * @param  pdata 读到的值放这里
  *
  * 大端拼包：先读到的 buf[0] 是最高 8 位。
  *   *pdata = (buf[0]<<24) | (buf[1]<<16) | (buf[2]<<8) | buf[3]
  */
int32_t VL53L0X_read_dword(uint8_t address, uint8_t index, uint32_t *pdata)
{
    uint8_t buf[4] = {0};
    int32_t status = VL53L0X_read_multi(address, index, buf, 4);

    *pdata = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
             ((uint32_t)buf[2] << 8)  | ((uint32_t)buf[3]);

    return status;
}

/*==============================================================================
 *  五、调试提示
 *    - 测距一直返回错误：先用万用表确认 SDA/SCL 有 4.7k 上拉，
 *      再检查 bsp_i2c.c 里 hi2c2 的 GPIO 是不是和你实际接线一致。
 *    - 想确认器件在不在：读 0xC0 寄存器（型号 ID），应返回 0xEE。
 *      读不到 0xEE 就说明 I2C 根本没通，跟算法无关。
 *============================================================================*/
