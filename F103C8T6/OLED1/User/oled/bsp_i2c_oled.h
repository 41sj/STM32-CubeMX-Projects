#ifndef __BSP_I2C_OLED_H
#define __BSP_I2C_OLED_H

#include "main.h"

#define IIC_TIMEOUT 100   //IIC通信超时时间，单位是毫秒
#define	OLED_SLAVE_ADDR 0X3C  //OLED从机地址
 
#define OLED_WR_CMD 0X00   //OLED写指令的标志数据
#define OLED_WR_DATA 0X40		//OLED写数据的标志数据


#endif
