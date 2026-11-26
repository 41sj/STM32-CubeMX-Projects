#ifndef __BSP_I2C_OLED_H
#define __BSP_I2C_OLED_H

#include "main.h"

#define IIC_TIMEOUT 100   //IIC通信超时时间，单位是毫秒
#define	OLED_SLAVE_ADDR 0X3C  //OLED从机地址
 
#define OLED_WR_CMD 0X00   //OLED写指令的标志数据
#define OLED_WR_DATA 0X40		//OLED写数据的标志数据

#define TEXTSIEZ_F6X8 6
#define TEXTSIEZ_F8X16 8
#define TEXTSIEZ_F16X16 16


#define OLED_ARRAY_SIZE(A) (sizeof(A)/sizeof(A[0]))

/************ 函数声明 ************/
void OLED_Init(void);
ErrorStatus OLED_CheckDevice(uint8_t slave_addr);
ErrorStatus OLED_WriteByte(uint8_t cmd, uint8_t byte);
ErrorStatus OLED_WriteBuffer(uint8_t cmd, uint8_t* buffer, uint32_t num);
void OLED_SetPos(uint8_t y, uint8_t x);
void OLED_Fill(uint8_t fill_data);
void OLED_CLS(void);
void OLED_FillFull(void);

void OLED_ShowChinese(uint8_t y,uint8_t x,uint8_t n,const uint8_t data_cn[][16]);
void OLED_ShowChinese_F16X16(uint8_t line,uint8_t offset,uint8_t n);
void OLED_ShowChar(uint8_t y,uint8_t x,uint8_t char_data,uint8_t textsize);
void OLED_ShowString (uint8_t y,uint8_t x,uint8_t * string_data,uint8_t textsize);
void OLED_ShowString_F8X16(uint8_t line,uint8_t offset,uint8_t * string_data);

void OLED_DrawBitMap(uint8_t x,uint8_t y,uint8_t width,uint8_t height,const uint8_t* bitmap);


#endif
