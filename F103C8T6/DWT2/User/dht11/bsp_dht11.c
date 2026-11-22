#include "dht11/bsp_dht11.h"
#include "dwt/bsp_dwt.h"


void DHT11_GPIO_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 使能GPIOA端口时钟 */
	//我们配置PA4引脚
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* 设置引脚为推挽输出 */
  GPIO_InitStruct.Pin = DHT11_DATA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;        // 推挽输出
  GPIO_InitStruct.Pull = GPIO_NOPULL;                // 不上拉不下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;       // 低速输出
  HAL_GPIO_Init(DHT11_DATA_GPIO_Port, &GPIO_InitStruct);

  /* 初始化时DHT11数据引脚 */
  HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin, GPIO_PIN_SET);
}

void DHT11_SetGPIOMode(uint32_t mode,uint32_t pull)
{
		GPIO_InitTypeDef GPIO_InitStruct={0};
		
		GPIO_InitStruct.Pin=DHT11_DATA_Pin;//选择DHT11的数据引脚
		GPIO_InitStruct.Mode=mode;//设置引脚模式
		GPIO_InitStruct.Pull=pull;//设置上拉或者下拉
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;//设置引脚速度
		
		HAL_GPIO_Init(DHT11_DATA_GPIO_Port, &GPIO_InitStruct);//初始化GPIO
}

uint8_t DHT11_ReadByte(void)
{
	uint8_t value=0;
	
	for(uint8_t i=0;i<8;++i)
	{
		//等待信号变高，开始传输第i位数据
		while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_RESET);
		
		DWT_DelayUs(40);//延时40微秒，判断是0还是1
		//如果40微秒后仍是高电平，表示该位为1
		if(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET)
		{
				value |= (1 << (7 - i));  // 高位先传！DHT11 先发 bit7，再 bit6…bit0
			
				//等待信号变低，开始接收下一位
				while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET);	
		}
		//如果40微秒后是低电平，该位为0
	}
	return value;//重复8次，读出一组数据
}

HAL_StatusTypeDef DHT11_ReadData(DHT11_DATA_TYPEDEF* data)
{
	//超时计数器
	uint8_t retry;
	
	//1.主机拉低总线，发送起始信号(至少18ms）
	DHT11_SetGPIOMode(GPIO_MODE_OUTPUT_PP,GPIO_NOPULL);//设置为推挽输出
	HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin,GPIO_PIN_RESET);
	DWT_DelayMs(20);//拉低电平20ms，通知DHT11开始传输数据
	HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin,GPIO_PIN_SET);
	DWT_DelayUs(30);//拉高等待30微秒
	
	//2.主机设置引脚为输入模式，等待DHT11响应信号,依靠外部上拉电阻，数据线回到高电平
	DHT11_SetGPIOMode(GPIO_MODE_INPUT,GPIO_PULLUP);
	
	//3.从机（DHT11）收到主机的起始信号之后，输出应答信号：（先拉低再拉高）
	

	//处于拉低，等待拉高响应信号（最多等100us），如果还是低电平就报错
	retry=0;
	while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_RESET)
	{
		if(++retry>100)
			return HAL_ERROR;
		DWT_DelayUs(1);
	}
		//处于拉高，等待拉低响应信号（最多等100us），如果还是高电平就报错
	retry=0;
	while(HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,DHT11_DATA_Pin)==GPIO_PIN_SET)
	{
		if(++retry>100)
			return HAL_ERROR;
		DWT_DelayUs(1);
	}
	
	//4.读取5字节数据（湿度整数、小数，温度整数、小数，校验和）
	data->humi_int=DHT11_ReadByte();
	data->humi_deci=DHT11_ReadByte();
	data->temp_int=DHT11_ReadByte();
	data->temp_deci=DHT11_ReadByte();
	data->check_sum=DHT11_ReadByte();
	
	//5.校验数据是否正确
	uint8_t sum=data->humi_int+data->humi_deci+data->temp_int+data->temp_deci;
	return sum==data->check_sum?HAL_OK:HAL_ERROR;
}

