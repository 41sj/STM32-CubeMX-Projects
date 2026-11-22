#include "oled/bsp_i2c_oled.h"
#include "i2c/bsp_i2c.h"  
#include "usart/bsp_usart.h"



ErrorStatus OLED_CheckDevice(uint8_t slave_addr)
{
	uint8_t dummy=0;
	
	//检测通信,扫描 I2C 总线，检测对应地址的 OLED 屏幕有没有接上、地址对不对
	if(HAL_I2C_Master_Transmit(&hi2c1,(slave_addr<<1),&dummy,0,IIC_TIMEOUT)==HAL_OK)
	{
		return SUCCESS;
	}
	return ERROR;
}

ErrorStatus OLED_WriteByte(uint8_t cmd,uint8_t byte)
{
	uint8_t buf[2]={cmd,byte};
	
	// 通过I2C主机发送数据包给OLED设备，地址左移1位转为带读写位的地址，发送2个字节，超时为IIC_TIMEOUT
	if(HAL_I2C_Master_Transmit(&hi2c1,(OLED_SLAVE_ADDR<<1),buf,2,IIC_TIMEOUT)==HAL_OK)
	{
		return SUCCESS;
	}
	
	// 发送失败，打印错误信息，方便调试
	printf("OLED_WriteByte写入失败：cmd=0x%02X byte=0x%02X",cmd,byte);
	return ERROR;
}
