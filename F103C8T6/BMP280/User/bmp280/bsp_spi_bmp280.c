#include "bmp280/bsp_spi_bmp280.h"
#include "spi/bsp_spi.h"


BMP280_CalibData bmp280_calib={0};//定义校准系数结构体

void BMP280_CSB_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};  // 定义GPIO初始化结构体，初始清零

  __HAL_RCC_GPIOC_CLK_ENABLE();           // 开启GPIOC端口时钟
  __HAL_RCC_GPIOD_CLK_ENABLE();           // 开启GPIOD端口时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();           // 开启GPIOA端口时钟

  HAL_GPIO_WritePin(BMP280_CSB_GPIO_Port, BMP280_CSB_Pin, GPIO_PIN_SET);  // CSB默认高电平，取消片选
  //上电之后，只要你把 CSB 拉低一次 → 芯片直接切换到 SPI 模式，锁死在 SPI，不再响应 I2C

  GPIO_InitStruct.Pin = BMP280_CSB_Pin;    // 指定CSB引脚
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; // 设置为推挽输出
  GPIO_InitStruct.Pull = GPIO_NOPULL;       // 不配置上下拉电阻
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // 输出速度低速
  HAL_GPIO_Init(BMP280_CSB_GPIO_Port, &GPIO_InitStruct); // 完成CSB引脚初始化
}

uint8_t SPI_BMP280_ReadReg(uint8_t reg)
{
    uint8_t tx_data[2];
    uint8_t rx_data[2];
    tx_data[0]=reg|0x80;// 寄存器地址最高位置1，标记为SPI读操作
    tx_data[1]=0xFF;
    
    BMP280_CSB_LOW();
    //同时发送 tx_buf 的数据，同步把 MISO 线上收到的数据存进 rx_buf，发送和接收同步进行，字节数量一样。
    HAL_SPI_TransmitReceive(&hspi1,tx_data,rx_data,2,HAL_MAX_DELAY);
    BMP280_CSB_HIGH();
    return rx_data[1];
}
void SPI_BMP280_ReadBuffer(uint8_t reg,uint8_t* buffer,uint32_t size)
{
    uint8_t tx_data=reg|0x80;// 寄存器地址最高位置1，标记为SPI读操作
    
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,&tx_data,1,HAL_MAX_DELAY);//发送寄存器地址
    HAL_SPI_Receive(&hspi1,buffer,size,HAL_MAX_DELAY);//开始陆续读取
    BMP280_CSB_HIGH();
}



void SPI_BMP280_WriteReg(uint8_t reg,uint8_t data)
{
    uint8_t tx_data[2];
    tx_data[0]=reg&0x7F;//写操作最高位为0，只保留低 7 位、把最高位（bit7）清零
    tx_data[1]=data;
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,tx_data,2,HAL_MAX_DELAY);
    BMP280_CSB_HIGH();
}
void SPI_BMP280_WriteBuffer(uint8_t reg,uint8_t* buffer,uint32_t size)
{
    uint8_t tx_data=reg&0x7F;//写操作最高位为0，只保留低 7 位、把最高位（bit7）清零
    BMP280_CSB_LOW();
    HAL_SPI_Transmit(&hspi1,&tx_data,1,HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi1,buffer,size,HAL_MAX_DELAY);    
    BMP280_CSB_HIGH();
}

//读取BMP280设备ID
uint8_t SPI_BMP280_ReadID(void)
{
    return SPI_BMP280_ReadReg(BMP280_REGADDR_ID);
}
//获取BMP280状态
uint8_t SPI_BMP280_GetStatus(void)
{
   uint8_t device_status=0;
   device_status=SPI_BMP280_ReadReg(BMP280_REGADDR_STATUS);//读取状态寄存器
   //& 按位与：只要 bit0 (复制)或者 bit3(测量) 任意一位是 1，表达式结果就非 0，if 成立
   if(device_status&0x09)//只要芯片在测量、或者在更新校准参数，就判定为忙
   {
    return 1;
   }
   else
   {
    return 0;
   }
}
//重启设备(启动时间约2ms)
void SPI_BMP280_Reset(void)
{
    uint8_t cmd=BMP280_SOFT_RESET_COMMAND;
    SPI_BMP280_WriteReg(BMP280_REGADDR_SOFT_RESET,cmd);//向软复位地址发送复位命令
    HAL_Delay(2);
    while(SPI_BMP280_GetStatus()!=0);//等待设备空闲
}
//获取校准系数
void SPI_BMP280_GetCalibration(BMP280_CalibData *calib)
{
    uint8_t buffer[24];  // 存放从寄存器读出的原始24字节数据

    // 从0x88地址开始，连续读取24个字节的校准数据
    SPI_BMP280_ReadBuffer(BMP280_REGADDR_DIGT1_LSB, buffer, 24);

    // 解析温度校正系数，每两个字节拼成1个16bit系数
    calib->dig_t1 = (uint16_t)(buffer[1] << 8) | buffer[0];  // 0x88~0x89
    calib->dig_t2 = (int16_t) (buffer[3] << 8) | buffer[2];  // 0x8A~0x8B
    calib->dig_t3 = (int16_t) (buffer[5] << 8) | buffer[4];  // 0x8C~0x8D

    // 解析气压校正系数，每两个字节拼成1个16bit系数
    calib->dig_p1 = (uint16_t)(buffer[7] << 8) | buffer[6];   // 0x8E~0x8F
    calib->dig_p2 = (int16_t) (buffer[9] << 8) | buffer[8];   // 0x90~0x91
    calib->dig_p3 = (int16_t) (buffer[11] << 8) | buffer[10]; // 0x92~0x93
    calib->dig_p4 = (int16_t) (buffer[13] << 8) | buffer[12]; // 0x94~0x95
    calib->dig_p5 = (int16_t) (buffer[15] << 8) | buffer[14]; // 0x96~0x97
    calib->dig_p6 = (int16_t) (buffer[17] << 8) | buffer[16]; // 0x98~0x99
    calib->dig_p7 = (int16_t) (buffer[19] << 8) | buffer[18]; // 0x9A~0x9B
    calib->dig_p8 = (int16_t) (buffer[21] << 8) | buffer[20]; // 0x9C~0x9D
    calib->dig_p9 = (int16_t) (buffer[23] << 8) | buffer[22]; // 0x9E~0x9F

/*     //校准系数调试打印
    printf("dig_t1: %d\r\n", calib->dig_t1);
    printf("dig_t2: %d\r\n", calib->dig_t2);
    printf("dig_t3: %d\r\n", calib->dig_t3);
    printf("dig_p1: %d\r\n", calib->dig_p1);
    printf("dig_p2: %d\r\n", calib->dig_p2);
    printf("dig_p3: %d\r\n", calib->dig_p3);
    printf("dig_p4: %d\r\n", calib->dig_p4);
    printf("dig_p5: %d\r\n", calib->dig_p5);
    printf("dig_p6: %d\r\n", calib->dig_p6);
    printf("dig_p7: %d\r\n", calib->dig_p7);
    printf("dig_p8: %d\r\n", calib->dig_p8);
    printf("dig_p9: %d\r\n", calib->dig_p9);
 */
}

/**
 * @brief 设置过采样
 * @param osrs_p 气压过采样设置（0~5）
 * @param osrs_t 温度过采样设置（0~5）
 * @retval 0 设置成功
 *         1 设置失败
 */
uint8_t SPI_BMP280_SetOverSampling(uint8_t osrs_p,uint8_t osrs_t)
{
    uint8_t ctrl_meas=0;//用来临时存放 0xF4（CTRL_MEAS）寄存器的值

    //参数校验：最大支持5(即16倍过采样)
    if(osrs_p>5||osrs_t>5)
    {
        return 1;
    }
    //读取当前寄存器的值
    ctrl_meas=SPI_BMP280_ReadReg(BMP280_REGADDR_CTRL_MEAS_POWER_MODE);
    //清除原有过采样配置位(bit7-5温度，bit4-2气压),& 的优先级高于 |,要提前加小括号
    ctrl_meas&=~((0x07<<5)|(0x07<<2));
    //设置新的过采样值
    ctrl_meas |= (osrs_t << 5) | (osrs_p << 2);

    //写回寄存器
    SPI_BMP280_WriteReg(BMP280_REGADDR_CTRL_MEAS_POWER_MODE,ctrl_meas);
    return 0;
}

/**
 * @brief 滤波器系数和采样间隔时间设置
 * @param t_standby 采样间隔时间
 *         0: 0.5ms
 *         1: 62.5ms
 *         2: 125ms
 *         3: 250ms
 *         4: 500ms
 *         5: 1000ms
 *         6: 2000ms
 *         7: 4000ms
 * @param filter 滤波器系数
 *         0: 关闭
 *         1: 2
 *         2: 4
 *         3: 8
 *         4: 16
 * @retval 无
 */
void SPI_BMP280_SetConfig(uint8_t t_standby,uint8_t filter)
{
    uint8_t config_temp=0;
    //只保留低 3 位，把超过 7 的高位清掉，防止参数越界。
    t_standby&=0x07;
    filter&=0x07;
    //bit1、bit0芯片手册明确标注为保留位，组合配置
    config_temp=(t_standby<<5)|(filter<<2);
    SPI_BMP280_WriteReg(BMP280_REGADDR_CONFIG,config_temp);
}

//设置工作模式，0睡眠，1-2单次测量，3连续测量
void SPI_BMP280_SetMode(uint8_t mode)
{
    //读取CTRL_MEAS当前寄存器的值（包括工作模式、过采样设置）
    uint8_t mode_temp=SPI_BMP280_ReadReg(BMP280_REGADDR_CTRL_MEAS_POWER_MODE);
    //清除当前工作模式
    mode_temp&=0xFC;
    //只保留 mode 的低两位,写入新的工作模式
    mode_temp|=(mode&0x03);
    SPI_BMP280_WriteReg(BMP280_REGADDR_CTRL_MEAS_POWER_MODE,mode_temp);
}
//初始化
void SPI_BMP280_Init(void)
{
    MX_SPI1_Init();
    BMP280_CSB_GPIO_Init();

    //检测设备ID
    while (1)
    {
        if(BMP280_CHIP_ID==SPI_BMP280_ReadID())
        {
            printf("\r\n 检测到BMP280! \r\n");
            printf("BMP280_ID: 0x%X \r\n",BMP280_CHIP_ID);
            break;
        }
    }

    //软件复位
    SPI_BMP280_Reset();
    //读取校准系数
    SPI_BMP280_GetCalibration(&bmp280_calib);
    //设置过采样
    while(SPI_BMP280_SetOverSampling(5,BMP280_OVERSAMPLING_8X));
    //设置滤波器系数和采样间隔
    SPI_BMP280_SetConfig(BMP280_CONFIG_STADBY_125_5,4);
    //设置电源模式为连续模式
    SPI_BMP280_SetMode(BMP280_POWER_MODE_NORMAL);
}

/**
 * @brief 读取BMP280原始气压与温度ADC数据
 * @param  sensor_data: 存储传感器数据的结构体指针
 * @note   从寄存器 0xF7 开始连续读取 6 字节数据
 * @retval 无
 */
void BMP280_ReadRawData(BMP280_SensorData *sensor_data)
{
    uint8_t buffer[6] = {0};  // 定义缓存数组，用于存放读取的寄存器数据

    // 读取 BMP280 寄存器数据（0xF7 开始，共 6 个字节）
    SPI_BMP280_ReadBuffer(BMP280_REGADDR_DATA, buffer, 6);

    // 解析气压（20 位数据，对应寄存器 0xF7~0xF9）
    sensor_data->pressure_adc = (int32_t)((buffer[0] << 12) | (buffer[1] << 4) | (buffer[2] >> 4));

    // 解析温度（20 位数据，对应寄存器 0xFA~0xFC）
    sensor_data->temperature_adc = (int32_t)((buffer[3] << 12) | (buffer[4] << 4) | (buffer[5] >> 4));
}

/**
 * @brief 温度补偿计算（返回单位为 0.01℃）
 * @param  sensor_data: 存储传感器数据的结构体指针
 * @note   补偿计算公式来源于 BMP280 数据手册
 * @retval 无
 */
void BMP280_Compensate_T(BMP280_SensorData *sensor_data)
{
    double var1, var2;

    // 计算温度补偿中间值 var1
    var1 = (((double)sensor_data->temperature_adc) / 16384.0 - ((double)bmp280_calib.dig_t1) / 1024.0) *
           ((double)bmp280_calib.dig_t2);

    // 计算温度补偿中间值 var2
    var2 = ((((double)sensor_data->temperature_adc) / 131072.0 - ((double)bmp280_calib.dig_t1) / 8192.0) *
            (((double)sensor_data->temperature_adc) / 131072.0 - ((double)bmp280_calib.dig_t1) / 8192.0)) *
           ((double)bmp280_calib.dig_t3);

    // 计算 t_fine（气压补偿计算依赖该值）
    sensor_data->t_fine = (int32_t)(var1 + var2);

    // 计算实际温度（单位：摄氏度）
    sensor_data->temperature = (var1 + var2) / 5120.0;

    // 转换为 0.01℃ 单位
    sensor_data->temperature = sensor_data->temperature * 100;
}
/**
 * @brief 气压补偿计算（返回单位为 Pa）
 * @param  sensor_data: 存储传感器数据的结构体指针
 * @note   必须先计算温度，得到 t_fine 后才能计算气压
 * @retval 无
 */
void BMP280_Compensate_P(BMP280_SensorData *sensor_data)
{
    double var1, var2;

    // 计算气压补偿中间值 var1、var2
    var1 = ((double)sensor_data->t_fine / 2.0) - 64000.0;
    var2 = var1 * var1 * ((double)bmp280_calib.dig_p6 / 32768.0);
    var2 = var2 + var1 * ((double)bmp280_calib.dig_p5 * 2.0);
    var2 = (var2 / 4.0) + (((double)bmp280_calib.dig_p4 * 65536.0));

    var1 = (((double)bmp280_calib.dig_p3 * var1 * var1 / 524288.0) +
            ((double)bmp280_calib.dig_p2 * var1)) / 524288.0;
    var1 = (1.0 + var1 / 32768.0) * ((double)bmp280_calib.dig_p1);

    // 计算实际气压值（Pa）
    sensor_data->pressure = 1048576.0 - (double)sensor_data->pressure_adc;
    sensor_data->pressure = (sensor_data->pressure - (var2 / 4096.0)) * 6250.0 / var1;

    // 气压补偿后修正值
    var1 = ((double)bmp280_calib.dig_p9) * sensor_data->pressure * sensor_data->pressure / 2147483648.0;
    var2 = sensor_data->pressure * ((double)bmp280_calib.dig_p8 / 32768.0);

    // 得到最终气压值（Pa）
    sensor_data->pressure = sensor_data->pressure + (var1 + var2 + ((double)bmp280_calib.dig_p7)) / 16.0;
}

