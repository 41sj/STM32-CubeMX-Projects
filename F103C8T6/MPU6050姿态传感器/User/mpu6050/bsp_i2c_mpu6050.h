#ifndef BSP_I2C_MPU6050
#define BSP_I2C_MPU6050

#include "main.h"

extern uint8_t mpu6050_int_flag;

#define MPU6050_INT_PIN_Pin GPIO_PIN_8
#define MPU6050_INT_PIN_GPIO_Port GPIOB
#define MPU6050_INT_PIN_EXTI_IRQn EXTI9_5_IRQn
#define MPU6050_AD0_PIN_Pin GPIO_PIN_9
#define MPU6050_AD0_PIN_GPIO_Port GPIOB

#define MPU6050_AD0D_SLAVER_ARRD  (0x68)       // MPU6050姿态传感器AD0下拉时的地址
#define MPU6050_AD0U_SLAVER_ARRD  (0x69)       // MPU6050姿态传感器AD0上拉时的地址

// ========== 2. 寄存器地址【核心，加粗】==========
#define MPU6050_REG_PWR_MGMT_1   0x6B   // 电源管理1，唤醒/复位
#define MPU6050_REG_WHO_AM_I     0x75   // ID寄存器，读出来正常0x68
#define MPU6050_REG_SMPLRT_DIV   0x19   // 采样率分频器
#define MPU6050_REG_CONFIG       0x1A   // 配置DLPF低通滤波器
#define MPU6050_REG_GYRO_CONFIG  0x1B   // 陀螺仪量程配置
#define MPU6050_REG_ACCEL_CONFIG 0x1C   // 加速度计量程配置

#define MPU6050_REG_ACCEL_XOUT_H 0x3B   // 加速度X高字节，连续读起始地址
#define MPU6050_REG_ACCEL_XOUT_L 0x3C
#define MPU6050_REG_ACCEL_YOUT_H 0x3D
#define MPU6050_REG_ACCEL_YOUT_L 0x3E
#define MPU6050_REG_ACCEL_ZOUT_H 0x3F
#define MPU6050_REG_ACCEL_ZOUT_L 0x40

#define MPU6050_REG_TEMP_OUT_H   0x41   // 温度高字节
#define MPU6050_REG_TEMP_OUT_L   0x42

#define MPU6050_REG_GYRO_XOUT_H  0x43   // 陀螺仪X高字节
#define MPU6050_REG_GYRO_XOUT_L  0x44
#define MPU6050_REG_GYRO_YOUT_H  0x45
#define MPU6050_REG_GYRO_YOUT_L  0x46
#define MPU6050_REG_GYRO_ZOUT_H  0x47
#define MPU6050_REG_GYRO_ZOUT_L  0x48

#define MPU6050_REG_INT_PIN_CFG  0x37   // 中断引脚配置
#define MPU6050_REG_INT_ENABLE   0x38   // 中断使能
#define MPU6050_REG_INT_STATUS   0x3A   // 中断状态，读它才会清掉中断锁存

// ========== 3. 配置位宏（写寄存器用）==========
// PWR_MGMT_1 电源寄存器
#define MPU6050_PWR_RESET        (1 << 7)  // 软件复位
#define MPU6050_SLEEP_BIT        (1 << 6)  // 睡眠位，0=唤醒

// DLPF 低通滤波器（REG_CONFIG）
#define MPU6050_DLPF_0           0x00  // 带宽260Hz，延迟0ms
#define MPU6050_DLPF_1           0x01  // 带宽184Hz
#define MPU6050_DLPF_2           0x02  // 带宽94Hz
#define MPU6050_DLPF_3           0x03  // 带宽44Hz（常用）
#define MPU6050_DLPF_4           0x04  // 带宽21Hz
#define MPU6050_DLPF_5           0x05  // 带宽10Hz
#define MPU6050_DLPF_6           0x06  // 带宽5Hz

// 陀螺仪量程 GYRO_CONFIG
#define MPU6050_GYRO_FS_250      0x00  // ±250 °/s
#define MPU6050_GYRO_FS_500      0x08  // ±500 °/s
#define MPU6050_GYRO_FS_1000     0x10  // ±1000 °/s
#define MPU6050_GYRO_FS_2000     0x18  // ±2000 °/s

// 加速度量程 ACCEL_CONFIG
#define MPU6050_ACCEL_FS_2G      0x00  // ±2g
#define MPU6050_ACCEL_FS_4G      0x08  // ±4g
#define MPU6050_ACCEL_FS_8G      0x10  // ±8g
#define MPU6050_ACCEL_FS_16G     0x18  // ±16g

// ========== 4. 灵敏度系数宏（原始值转物理值，重点！）==========
#define MPU6050_ACCEL_SENS_2G    16384.0f
#define MPU6050_ACCEL_SENS_4G    8192.0f
#define MPU6050_ACCEL_SENS_8G    4096.0f
#define MPU6050_ACCEL_SENS_16G   2048.0f

#define MPU6050_GYRO_SENS_250    131.0f
#define MPU6050_GYRO_SENS_500    65.5f
#define MPU6050_GYRO_SENS_1000   32.8f
#define MPU6050_GYRO_SENS_2000   16.4f

#define MPU6050_TEMP_SENS        340.0f  // 温度灵敏度
#define MPU6050_TEMP_OFFSET      36.53f  // 温度偏移

// ========== 5. 采样率公式宏 ==========
// 采样率 = 8000 / (1 + SMPLRT_DIV) （DLPF开启后内部基准变成1kHz）
#define MPU6050_SAMPLE_RATE_BASE 1000

#endif /* BSP_I2C_MPU6050 */
