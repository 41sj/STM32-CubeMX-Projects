#include "oled/bsp_i2c_oled.h"
#include "i2c/bsp_i2c.h"  
#include "usart/bsp_usart.h"
#include "fonts/bsp_fonts.h"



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

ErrorStatus OLED_WriteByte(uint8_t cmd,uint8_t byte)//单字节写入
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

ErrorStatus OLED_WriteBuffer(uint8_t cmd,uint8_t *buffer,uint32_t num)//多字节写入
{
	//最大256字节，可根据实际OLED限制调整
	uint8_t buf[256];
	if(num>sizeof(buf)-1)
	{
		return ERROR;
	}
	buf[0]=cmd;//将第一个字节为命令/数据标识
	memcpy(&buf[1],buffer,num);//将实际数据复制到buf数组，从第二个字节开始存放
	
	//通过I2C发送数据给OLED，发送长度为num+1（+1是控制字节写入还是读取）
	HAL_StatusTypeDef status=HAL_I2C_Master_Transmit(&hi2c1,OLED_SLAVE_ADDR<<1,buf,num+1,IIC_TIMEOUT);
	if(status==HAL_OK)
		return SUCCESS;
	//发送失败，打印调试信息
	printf("OLED_WriteBuffer写入失败：cmd=0x%02X len=%u \r\n",cmd,num);
	return ERROR;

}
//y：页地址，对应OLED行。每页8个像素高
//x ：列地址，对应OLED列
void OLED_SetPos(uint8_t y,uint8_t x)
{
	uint8_t pos_buf[3]={
		y+0xB0,//设置页命令的起始编号，0xB0是页起始编号
		//协议要求拆成高 4 位、低 4 位两条命令
		((x&0xf0)>>4|0x10),//设置列高4位
		(x&0x0F)//设置列低4位
	};
	//通过写命令方式将位置发送给OELD，3字节
	OLED_WriteBuffer(OLED_WR_CMD,pos_buf,sizeof(pos_buf));
}


void OLED_Fill(uint8_t fill_data)//填充整个屏幕，0x00全黑，0xFF全亮
{
	uint8_t data_buff_temp[128]={0};
	//将数组的128个字节全部设置为fill_data，准备写入整行数据
	memset(data_buff_temp,fill_data,128);
	
	
	//OLED共有8页每页128列，循环写入数据
	for(uint8_t i=0;i<8;++i)
	{
		OLED_SetPos(i,0);//设置光标位置从第i行，第0列开始
		//通过写数据方式
		OLED_WriteBuffer(OLED_WR_DATA,data_buff_temp,OLED_ARRAY_SIZE(data_buff_temp));//写入整页数据
		
	}
}
void OLED_CLS(void)//清屏
{
	OLED_Fill(0x00);
}
void OLED_FillFull(void)
{
	OLED_Fill(0xff);	
}

void OLED_Init(void)
{
	HAL_Delay(100);//延时保证电源稳定
	while(OLED_CheckDevice(OLED_SLAVE_ADDR)!=SUCCESS);//检测到OLED设备才继续往下
	
	//控制显示
	OLED_WriteByte(OLED_SLAVE_ADDR,0xAE);//设置显示打开/关闭 (AFh/AEh)
	
	//控制内存寻址模式
	OLED_WriteByte(OLED_SLAVE_ADDR,0x20);//设置内存寻址模式(20h)
	OLED_WriteByte(OLED_SLAVE_ADDR,0x02);//00b，水平寻址模式;01b，垂直寻址模式;10b，页面寻址模式(RESET);11，无效
	
	//页起始地址
	OLED_WriteByte(OLED_SLAVE_ADDR,0xB0);//设置页面寻址模式的页面起始地址，0-7(B0-B7)(PAGE0-PAGE7)
	
	//COM输出扫描方向
	OLED_WriteByte(OLED_SLAVE_ADDR,0xA1);//设置左右方向，0xA1正常 0xA0左右反置
	OLED_WriteByte(OLED_SLAVE_ADDR,0xC8);//设置上下方向，0xC8正常 0xC0上下反置
	
	
	//页内列起始地址
	OLED_WriteByte(OLED_SLAVE_ADDR,0x00);//设置列地址低位0-7
	OLED_WriteByte(OLED_SLAVE_ADDR,0x10);//设置列地址高位0-F(10h-1Fh) 列序号=列地址低位*列地址高位(最高位不参与乘积)
	
	//页内起始地址
	OLED_WriteByte(OLED_SLAVE_ADDR,0x40);//设置起始行地址
	
		/* 设置对比度 */
	OLED_WriteByte(OLED_WR_CMD,0x81); //设置对比度控制寄存器(81h)
	OLED_WriteByte(OLED_WR_CMD,0xff); //0x00~0xff

	/* 设置显示方向 */
	OLED_WriteByte(OLED_WR_CMD,0xA1); //将列地址0映射到SEG0(A0h)/将列地址127映射到SEG0(A1h)
	OLED_WriteByte(OLED_WR_CMD,0xA6); //设置正常显示(A6h)/倒转显示(A7h)

	/* 设置多路复用率 */
	OLED_WriteByte(OLED_WR_CMD,0xA8); //多路复用率(A8h)
	OLED_WriteByte(OLED_WR_CMD,0x3F); //(1 ~ 64)

	/* 全屏显示 */
	OLED_WriteByte(OLED_WR_CMD,0xA4); //设置整个显示打开/关闭(A4恢复到RAM内容显示，输出遵循RAM内容/A5全屏显示，输出忽略RAM内容)

	/* 设置显示偏移量 */
	OLED_WriteByte(OLED_WR_CMD,0xD3); //设置显示偏移量(D3h)
	OLED_WriteByte(OLED_WR_CMD,0x00);

	/* 设置显示时钟分频比/振荡器频率 */
	OLED_WriteByte(OLED_WR_CMD,0xD5); //设置显示时钟分频比/振荡器频率
	OLED_WriteByte(OLED_WR_CMD,0xF0); //设定分割比

	/* 设置预充期 */
	OLED_WriteByte(OLED_WR_CMD,0xD9); //设置预充期
	OLED_WriteByte(OLED_WR_CMD,0x22);

	/* 设置com引脚硬件配置 */
	OLED_WriteByte(OLED_WR_CMD,0xDA); //设置com引脚硬件配置
	OLED_WriteByte(OLED_WR_CMD,0x12);

	/* 设置VCOMH取消选择级别 */
	OLED_WriteByte(OLED_WR_CMD,0xDB); //设置VCOMH取消选择级别
	OLED_WriteByte(OLED_WR_CMD,0x20); //0x20,0.77xVcc

	OLED_WriteByte(OLED_WR_CMD,0x8D); //设置DC-DC使能
	OLED_WriteByte(OLED_WR_CMD,0x14);

	/* 显示打开 */
	OLED_WriteByte(OLED_WR_CMD,0xAF); //设置显示打开/关闭(AFh/AEh)

	OLED_FillFull(); //全屏点亮，便于观察OLED显示是否正常工作
	OLED_CLS();    //初始化完成后清屏，确保屏幕全黑，清除残留显示内容

}

void OLED_ShowChinese(uint8_t y,uint8_t x,uint8_t n,const uint8_t data_cn[][16])
{
	// 定位到【上半页】的起始坐标
	OLED_SetPos(y,x);
	for(uint8_t i=0;i<16;++i)//写入上半部分16字节
	{
		//n = 汉字在字库数组里的索引号
		OLED_WriteByte(OLED_WR_DATA,data_cn[n*2][i]);
	}
	
	// 定位到【下半页】，往下8像素
	OLED_SetPos(y+1,x);
	
	
	for(uint8_t i=0;i<16;++i)//写入下半部分16字节
	{
		OLED_WriteByte(OLED_WR_DATA,data_cn[n*2+1][i]);
	}
}
void OLED_ShowChinese_F16X16(uint8_t line,uint8_t offset,uint8_t n)
{
	//简化版包装函数,四行八列
	OLED_ShowChinese(line*2,offset*16,n,chinese_library_16x16);
}

void OLED_ShowChar(uint8_t y,uint8_t x,uint8_t char_data,uint8_t textsize)
{
	uint32_t addr = char_data - 32;  // ASCII偏移：字库从空格(32)开始存
	
	switch(textsize)
	{
		case TEXTSIEZ_F6X8:
		OLED_SetPos(y,x);
		for(uint8_t i=0;i<6;++i)
		{
			OLED_WriteByte(OLED_WR_DATA,ascii_6x8_code[addr][i]);
		}
		break;
		
		case TEXTSIEZ_F8X16:
		OLED_SetPos(y,x);
		for(uint8_t i=0;i<8;++i)
		{
			OLED_WriteByte(OLED_WR_DATA,ascii_8x16_code[addr][i]);
		}
		OLED_SetPos(y+1,x);
		for(uint8_t i=0;i<8;++i)
		{
			OLED_WriteByte(OLED_WR_DATA,ascii_8x16_code[addr][i+8]);
		}
		break;
		
		default:
			break;
	}

}
void OLED_ShowString (uint8_t y,uint8_t x,uint8_t * string_data,uint8_t textsize)
{
	for(uint8_t  i=0;*string_data!='\0';++i)
	{
		OLED_ShowChar(y,x+i*textsize,*string_data++,textsize);
	}
}
void OLED_ShowString_F8X16(uint8_t line,uint8_t offset,uint8_t * string_data)
{
	//8X16比汉字16X16在很响上更窄，所以x偏移只有8倍；但在纵向上一样是16字节（2页），一样是2倍
	OLED_ShowString(line*2,offset*8,string_data,TEXTSIEZ_F8X16);
}


/**
 * @brief  OLED 显示位图（支持自动对齐与裁剪）
 * @param  x: 起始列坐标（0~127）
 * @param  y: 起始像素行坐标（0~63）
 * @param  width: 图像宽度（像素）
 * @param  height: 图像高度（像素）
 * @param  bitmap: 图像数据指针（每列每页排布）
 * @retval 无
 */
void OLED_DrawBitMap(uint8_t x,uint8_t y,uint8_t width,uint8_t height,const uint8_t* bitmap)//显示位图
{
	uint8_t page_start,page_count;
	uint8_t x_end;
	uint32_t raw_size;
	uint32_t j=0;
	
	//先对起始页处理，裁剪图像
	if(y%8!=0)
	{
		y=(y/8+1)*8;//向上取整后转换为8的倍数
	}
	page_start =y/8;//一页有8位
	
	page_count=(height+7)/8;//图像页数，非8倍高度自动补页
	
	//列范围裁剪
	if(x>=128) return;
	if(x+width>128) width=128-x;
	
	//行范围裁剪
	if(page_start>=8) return;
	if(page_start+page_count>8) page_count=8-page_start;
	
	//数据总量限制
	raw_size=width*page_count;
	if(raw_size>1024) raw_size=1024;
	
	x_end=width+x;
	
	//分页写入
	for(uint8_t page=0;page<page_count;page++)
	{
		OLED_SetPos(page_start+page,x);
		for(uint16_t col=x;col<x_end;col++)
		{
			OLED_WriteByte(OLED_WR_DATA,bitmap[j++]);
			if(j>=raw_size)
				return;
		}
	}
	
}

