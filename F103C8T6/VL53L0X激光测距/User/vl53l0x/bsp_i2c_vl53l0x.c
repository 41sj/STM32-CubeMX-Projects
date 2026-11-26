#include "vl53l0x/bsp_i2c_vl53l0x.h"
#include "led/bsp_led.h"
#include "usart/bsp_usart.h"
#include "i2c/bsp_i2c.h"

volatile uint8_t vl53l0x_int_flag = 0;
VL53L0X_Dev_t vl53l0x_dev;          // 设备I2C参数结构体

void VL_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 开启GPIO端口时钟 */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* XSHUT引脚初始电平：拉低，VL53L0X复位 */
  HAL_GPIO_WritePin(VL53L0X_XSH_GPIO_Port, VL53L0X_XSH_Pin, GPIO_PIN_RESET);

  /* 配置XSHUT复位引脚：推挽输出，无上下拉，低速 */
  GPIO_InitStruct.Pin = VL53L0X_XSH_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(VL53L0X_XSH_GPIO_Port, &GPIO_InitStruct);

  /* 配置INT中断引脚：外部中断，下降沿触发，无上下拉 */
  GPIO_InitStruct.Pin = VL53L0X_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(VL53L0X_INT_GPIO_Port, &GPIO_InitStruct);

  /* 配置EXTI9_5中断优先级并使能中断通道 */
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == VL53L0X_INT_Pin)
  {
    vl53l0x_int_flag = 1; // 设置VL53L0X中断标志
    R_LED_TOGGLE(); // 中断触发时切换红灯状态
  }
}

void VL53L0X_PrintError(VL53L0X_Error status)
{
    char buf[VL53L0X_MAX_STRING_LENGTH];
    VL53L0X_GetPalErrorString(status, buf);    // 获取错误字符串
    printf("API 状态: %d : %s\r\n", status, buf);    // 打印错误码与信息
}

VL53L0X_Error VL53L0X_AddrSet(VL53L0X_Dev_t *dev, uint8_t newAddr)
{
    uint16_t Id;
    uint8_t FinalAddress;
    VL53L0X_Error Status = VL53L0X_ERROR_NONE;
    uint8_t sta = 0x00;

    FinalAddress = newAddr;

    /* 新设备I2C地址与旧地址一致，直接退出 */
    if (FinalAddress == dev->I2cDevAddr)
        return VL53L0X_ERROR_NONE;

    /* 在进行第一个寄存器访问之前设置I2C标准模式(400Khz) */
    Status = VL53L0X_WrByte(dev, 0x88, 0x00);
    if (Status != VL53L0X_ERROR_NONE)
    {
        /* 设置I2C标准模式出错 */
        sta = 0x01;
        goto error;
    }

    /* 尝试使用默认的0x52地址读取一个寄存器 */
    Status = VL53L0X_RdWord(dev, VL53L0X_REG_IDENTIFICATION_MODEL_ID, &Id);
    if (Status != VL53L0X_ERROR_NONE)
    {
        /* 读取寄存器出错 */
        sta = 0x02;
        goto error;
    }
    if (Id == 0xEEAA)
    {
        /* 设置设备新的I2C地址 */
        Status = VL53L0X_SetDeviceAddress(dev, FinalAddress);
        if (Status != VL53L0X_ERROR_NONE)
        {
            /* 设置I2C地址出错 */
            sta = 0x03;
            goto error;
        }
        /* 修改参数结构体的I2C地址 */
        dev->I2cDevAddr = FinalAddress;
        /* 检查新的I2C地址读写是否正常 */
        Status = VL53L0X_RdWord(dev, VL53L0X_REG_IDENTIFICATION_MODEL_ID, &Id);
        if (Status != VL53L0X_ERROR_NONE)
        {
            /* 新I2C地址读写出错 */
            sta = 0x04;
            goto error;
        }
    }
error:
    if (Status != VL53L0X_ERROR_NONE)
    {
        /* 打印错误信息 */
        VL53L0X_PrintError(Status);
    }
    if (sta != 0)
        printf("sta:0x%x\r\n", sta);
    return Status;
}

void VL53L0X_Reset(VL53L0X_Dev_t *dev)
{
    uint8_t old_addr;
    /* 保存设备上电前设置的原始 I2C 地址 */
    old_addr = dev->I2cDevAddr;

    /* 通过 XSH 引脚关闭模块 */
    HAL_GPIO_WritePin(VL53L0X_XSH_GPIO_Port, VL53L0X_XSH_Pin, GPIO_PIN_RESET);
    HAL_Delay(30);

    /* 再次拉高 XSH，模块上电，进入默认地址模式（0x52） */
    HAL_GPIO_WritePin(VL53L0X_XSH_GPIO_Port, VL53L0X_XSH_Pin, GPIO_PIN_SET);
    HAL_Delay(30);

    /* 设置为上电默认地址 0x52（8位地址）以便能与模块通信 */
    dev->I2cDevAddr = VL53L0X_Addr;

    /* 初始化模块内部状态 */
    VL53L0X_DataInit(dev);

    /* 恢复用户原来设置的地址 */
    VL53L0X_AddrSet(dev, old_addr);
}

mode_data Mode_data[] =
{
    // 默认模式
    {
        (FixPoint1616_t)(0.25 * 65536),  // 0.25 → 16384
        (FixPoint1616_t)(18 * 65536),    // 18 → 1179648
        33000,
        14,
        10
    },
    // 高精度模式
    {
        (FixPoint1616_t)(0.25 * 65536),
        (FixPoint1616_t)(18 * 65536),
        200000,
        14,
        10
    },
    // 长距离模式
    {
        (FixPoint1616_t)(0.1 * 65536),   // 0.1 → 6554
        (FixPoint1616_t)(60 * 65536),    // 60 → 3932160
        33000,
        18,
        14
    },
    // 高速模式
    {
        (FixPoint1616_t)(0.25 * 65536),
        (FixPoint1616_t)(32 * 65536),    //32 → 2097152
        20000,
        14,
        10
    }
};

/**
 * @brief  配置VL53L0X测量模式
 * @param  dev: 设备I2C参数结构体指针
 * @param  mode: 测量模式，0:默认；1:高精度；2:长距离；3:高速
 * @retval 状态信息，VL53L0X_Error类型
 */
VL53L0X_Error VL53L0X_SetMode_Simple(VL53L0X_Dev_t *dev, uint8_t mode)
{
    VL53L0X_Error status = VL53L0X_ERROR_NONE;
    uint32_t refSpadCount = 0;
    uint8_t  isApertureSpads = 0;
    uint8_t  VhvSettings = 0, PhaseCal = 0;

    /* 复位传感器，保证模式切换稳定 */
    VL53L0X_Reset(dev);

    /* 静态初始化 */
    status = VL53L0X_StaticInit(dev);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 执行参考校准 */
    status = VL53L0X_PerformRefCalibration(dev, &VhvSettings, &PhaseCal);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 执行参考SPAD管理 */
    status = VL53L0X_PerformRefSpadManagement(dev, &refSpadCount, &isApertureSpads);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设定设备工作模式为单次测量 */
    status = VL53L0X_SetDeviceMode(dev, VL53L0X_DEVICEMODE_SINGLE_RANGING);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 启用SIGMA范围检查（过滤噪声、异常值） */
    status = VL53L0X_SetLimitCheckEnable(dev, VL53L0X_CHECKENABLE_SIGMA_FINAL_RANGE, 1);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 启用信号速率范围检查（过滤弱信号无效测距） */
    status = VL53L0X_SetLimitCheckEnable(dev, VL53L0X_CHECKENABLE_SIGNAL_RATE_FINAL_RANGE, 1);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设置sigma范围阈值 */
    status = VL53L0X_SetLimitCheckValue(dev,
                                       VL53L0X_CHECKENABLE_SIGMA_FINAL_RANGE,
                                       Mode_data[mode].sigmaLimit);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设置信号速率范围阈值 */
    status = VL53L0X_SetLimitCheckValue(dev,
                                       VL53L0X_CHECKENABLE_SIGNAL_RATE_FINAL_RANGE,
                                       Mode_data[mode].signalLimit);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设置测量时间预算 */
    status = VL53L0X_SetMeasurementTimingBudgetMicroSeconds(dev,
                                                           Mode_data[mode].timingBudget);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设置VCSEL脉冲周期 - 预备阶段 */
    status = VL53L0X_SetVcselPulsePeriod(dev,
                                         VL53L0X_VCSEL_PERIOD_PRE_RANGE,
                                         Mode_data[mode].preRangeVcselPeriod);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

    /* 设置VCSEL脉冲周期 - 最终阶段 */
    status = VL53L0X_SetVcselPulsePeriod(dev,
                                         VL53L0X_VCSEL_PERIOD_FINAL_RANGE,
                                         Mode_data[mode].finalRangeVcselPeriod);
    if (status != VL53L0X_ERROR_NONE)
        goto error;

error:
    VL53L0X_PrintError(status);
    return status;
}

/**
 * @brief  VL53L0X初始化，包含XSHUT硬件复位、I2C地址修改、模式配置
 * @param  dev: 设备I2C参数结构体指针
 * @param  mode: 测量模式，0:默认；1:高精度；2:长距离；3:高速
 * @retval 状态信息，VL53L0X_Error类型
 */
VL53L0X_Error VL53L0X_init(VL53L0X_Dev_t *dev, uint8_t mode)
{
    VL53L0X_Error Status = VL53L0X_ERROR_NONE;

    /* I2C地址(上电默认0x52) */
    dev->I2cDevAddr = VL53L0X_Addr;
    /* I2C通信模式 */
    dev->comms_type = 1;
    /* I2C通信速率 */
    dev->comms_speed_khz = 400;

    /* 初始化IIC */
    MX_I2C2_Init();
    /* 初始化对应引脚 */
    VL_GPIO_Init();

    /* 通过XSHUT引脚关闭模块 */
    HAL_GPIO_WritePin(VL53L0X_XSH_GPIO_Port, VL53L0X_XSH_Pin, GPIO_PIN_RESET);
    HAL_Delay(30);

    /* 再次拉高XSHUT，上电模块 */
    HAL_GPIO_WritePin(VL53L0X_XSH_GPIO_Port, VL53L0X_XSH_Pin, GPIO_PIN_SET);
    HAL_Delay(30);

    /* 设置VL53L0X传感器I2C地址 */
    Status = VL53L0X_AddrSet(dev, 0x50);
    if (Status != VL53L0X_ERROR_NONE)
        goto error;

    // 初始化内部数据结构
    Status = VL53L0X_DataInit(dev);
    if (Status)
    {
        printf("VL53L0X_DataInit 失败!!!\r\n");
        goto error;
    }

    /*配置测量模式*/
    while (VL53L0X_SetMode_Simple(dev, mode))
    {
        printf("VL53L0X_SetMode_Simple失败!!!\r\n");
    }

error:
    if (Status != VL53L0X_ERROR_NONE)
    {
        VL53L0X_PrintError(Status); /*打印错误信息*/
        return Status;
    }
    return Status;
}
