#include "dht11/bsp_dht11.h"
#include "dht11/app_dht11_oled.h"
#include "oled/bsp_i2c_oled.h"
#include "dwt/bsp_dwt.h"



static DHT11_DATA_TYPEDEF dht11_data={0};

void Dht11_ReadAndShow(void)
{
	OLED_ShowChinese_F16X16(0,2,4);
	OLED_ShowChinese_F16X16(0,3,5);
	OLED_ShowChinese_F16X16(0,4,6);
	OLED_ShowChinese_F16X16(0,5,7);
	if(DHT11_ReadData(&dht11_data)==HAL_OK)
	{
		//显示温度
		OLED_ShowChinese_F16X16(1,0,0);
		OLED_ShowChinese_F16X16(1,1,1);
		OLED_ShowString_F8X16(1,4,(uint8_t*)":");//l两个汉字4列，定位到第5列
		char temp_str[8];
		//sprintf把数字、变量拼成字符串，放到数组里
		sprintf(temp_str,"%2d.%1dC",dht11_data.temp_int,dht11_data.temp_deci);
		OLED_ShowString_F8X16(1,6,(uint8_t*)temp_str);//为了好看，我们多空出一个字符的宽度（8）也就是一位
		
		//显示湿度
		OLED_ShowChinese_F16X16(2,0,2);
		OLED_ShowChinese_F16X16(2,1,4);
		OLED_ShowString_F8X16(2,4,(uint8_t*)":");
		char humi_str[8];
		sprintf(humi_str,"%2d.%1dC",dht11_data.humi_int,dht11_data.humi_deci);
		OLED_ShowString_F8X16(2,6,(uint8_t*)humi_str);
		
		
	}
	else
	{
		OLED_ShowString_F8X16(1, 5, (uint8_t *)"DHT11");
		OLED_ShowString_F8X16(2, 4, (uint8_t *)"ERROR!!!");
	}
	DWT_DelayS(2);
	OLED_CLS();
	
}
