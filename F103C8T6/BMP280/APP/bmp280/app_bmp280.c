#include "bmp280/app_bmp280.h"
#include "bmp280/bsp_spi_bmp280.h"

//初始化传感器系数为0
BMP280_SensorData bmp280_data={0};

void BMP280_Task(void)
{
    SPI_BMP280_Init();

    while (1)
    {
        //读取原始数据，气压温度ADC值
        BMP280_ReadRawData(&bmp280_data);

        //补偿计算，必须先计算温度，气压依赖于温度
        BMP280_Compensate_T(&bmp280_data);
        BMP280_Compensate_P(&bmp280_data);
        
        printf("\r\n 温度：%.2f ℃ \r\n", bmp280_data.temperature / 100.0);
        printf("气压：%.3f KPa \r\n", bmp280_data.pressure / 1000.0);
        
        HAL_Delay(1000);
    }
}