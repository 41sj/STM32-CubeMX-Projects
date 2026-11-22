#include "dht11/bsp_dht11.h"
#include "dht11/app_dht11.h"


static DHT11_DATA_TYPEDEF dht11_data={0};

void Dht11_ReadAndPrint(void)
{
	if(DHT11_ReadData(&dht11_data)==HAL_OK)
	{
		if(dht11_data.temp_deci&0x80)
	{
		printf("温度为：-%d.%d ℃",dht11_data.temp_int,dht11_data.temp_deci);
	}
	else
	{
		printf("温度为：%d.%d ℃",dht11_data.temp_int,dht11_data.temp_deci);
	}
	if(dht11_data.humi_deci&0x80)
	{
		printf("湿度为：-%d.%d %%RH\r\n",dht11_data.humi_int,dht11_data.humi_deci);
	}
	else
	{
		printf("湿度为：%d.%d %%RH\r\n",dht11_data.humi_int,dht11_data.humi_deci);
	}
	}
	else
	{
		printf("读取DHT11数据错误！\r\n");
	}
}
