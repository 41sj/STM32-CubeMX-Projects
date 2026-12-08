#include "esp8266/bsp_esp8266.h"

#include "usart/bsp_usart.h"

uint8_t Debug_RxBuff[UART_RX_BUFF_LEN];
uint8_t ESP8266_RxBuff[UART_RX_BUFF_LEN];

void ESP8266_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  // 开启 GPIO 时钟
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  // 初始电平：ESP8266 IO、复位脚默认置高
  HAL_GPIO_WritePin(GPIOB, ESP8266_IO_Pin | ESP8266_RST_Pin, GPIO_PIN_SET);

  // 配置 ESP8266 IO、RST 引脚：推挽输出
  GPIO_InitStruct.Pin = ESP8266_IO_Pin | ESP8266_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}
/**功能函数*/

//ESP8266硬件复位,拉低（复位）→ 延时维持复位 → 拉高（释放复位，芯片跑起来）
void ESP8266_Reset(void)
{
    //拉低复位引脚
    HAL_GPIO_WritePin(ESP8266_RST_GPIO_Port,ESP8266_RST_Pin,GPIO_PIN_RESET);
    HAL_Delay(100);
    //再拉高
    HAL_GPIO_WritePin(ESP8266_RST_GPIO_Port,ESP8266_RST_Pin,GPIO_PIN_SET);
    HAL_Delay(500);//等待模块启动
}

//启动UART接收数据
void UART_StartReceive(void)
{
    //UART1开启空闲中断接收，得到数据缓冲区
    //当连续收到一个停止位之后，后面再没有新数据，总线保持空闲，硬件就置起 IDLE 标志，触发空闲中断,超过规定长度也会触发中断
    HAL_UARTEx_ReceiveToIdle_IT(&huart1,Debug_RxBuff,UART_RX_BUFF_LEN);
    //UART3使用DMA接收，得到数据缓冲区
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3,ESP8266_RxBuff,UART_RX_BUFF_LEN);
}

//编写回调函数
// 串口接收事件回调：空闲中断、收到指定长度数据都会触发
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if(huart->Instance == USART1)   // 上位机（调试串口）收到数据
  {
    // 把上位机收到的数据转发给 ESP8266
    HAL_UART_Transmit(&huart3, Debug_RxBuff, Size, HAL_MAX_DELAY);
    // 清空调试串口接收缓冲区
    memset(Debug_RxBuff, 0, UART_RX_BUFF_LEN);
    // 重新开启：空闲中断方式接收下一帧
    HAL_UARTEx_ReceiveToIdle_IT(&huart1, Debug_RxBuff, UART_RX_BUFF_LEN);
  }
  else if(huart->Instance == USART3)  // ESP8266 收到数据
  {
    // 将 ESP8266 的数据转发到上位机（中断方式发送）
    HAL_UART_Transmit_IT(&huart1, ESP8266_RxBuff, Size);
    // 清空缓冲区
    memset(Debug_RxBuff, 0, UART_RX_BUFF_LEN);
    // 重新开启：DMA + 空闲接收下一帧
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, ESP8266_RxBuff, UART_RX_BUFF_LEN);
  }
}
// 串口错误回调函数，串口发生错误时触发
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART3)
  {
    // 清除帧错误标志
    __HAL_UART_CLEAR_FEFLAG(huart);
    // 重新开启 ESP8266 的 DMA 空闲接收
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, ESP8266_RxBuff, UART_RX_BUFF_LEN);
  }
}

// ESP8266初始化函数
void ESP8266_Init(void)
{
  ESP8266_GPIO_Init();
  ESP8266_Reset();
  ESP8266_RX_DMA_Init();
  ESP8266_UART_Init();

  printf("这是一个ESP8266AT指令测试实验\n\n");
  printf("请使用串口调试助手发送\"AT+换行回车\"测试ESP8266是否准备好\n\n");

  UART_StartReceive();      // 启动串口接收任务
}
