#include "rs485/bsp_rs485.h"

#include "led/bsp_led.h"
#include "usart/bsp_usart.h"


uint8_t RS485_RxBuf[RS485_RX_BUF_SIZE];


void RS485_UART_Init(void)
{
  huart3.Instance = USART3;                  // 指定串口外设为USART3
  huart3.Init.BaudRate = 115200;             // 波特率115200
  huart3.Init.WordLength = UART_WORDLENGTH_8B; // 数据位8位
  huart3.Init.StopBits = UART_STOPBITS_1;    // 停止位1位
  huart3.Init.Parity = UART_PARITY_NONE;     // 无校验位
  huart3.Init.Mode = UART_MODE_TX_RX;        // 收发模式
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE; // 关闭硬件流控
  huart3.Init.OverSampling = UART_OVERSAMPLING_16; // 16倍过采样

  if (HAL_UART_Init(&huart3) != HAL_OK)      // 执行串口初始化
  {
    Error_Handler();                         // 初始化失败，进入错误处理函数
  }
}
void RS485_DIR_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* 开启GPIO端口时钟 */
  __HAL_RCC_GPIOC_CLK_ENABLE();  // 开启GPIOC时钟
  __HAL_RCC_GPIOD_CLK_ENABLE();  // 开启GPIOD时钟
  __HAL_RCC_GPIOB_CLK_ENABLE();  // 开启GPIOB时钟（RS485方向引脚在PB8）
  __HAL_RCC_GPIOA_CLK_ENABLE();  // 开启GPIOA时钟

  /* 设置DIR引脚初始电平：低电平，RS485默认接收模式 */
  HAL_GPIO_WritePin(RS485_DIR_GPIO_Port, RS485_DIR_Pin, GPIO_PIN_RESET);

  /* 配置RS485方向控制引脚 PB8 */
  GPIO_InitStruct.Pin = RS485_DIR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   // 推挽输出
  GPIO_InitStruct.Pull = GPIO_NOPULL;          // 无上下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; // 低速输出
  HAL_GPIO_Init(RS485_DIR_GPIO_Port, &GPIO_InitStruct);
}
void RS485_Init(void)
{
    RS485_UART_Init();
    RS485_DIR_Init();
    //开启空闲间断接收
    HAL_UARTEx_ReceiveToIdle_IT(&huart3,RS485_RxBuf,RS485_RX_BUF_SIZE);
    //接收状态下绿灯亮
    G_LED_ON_ONLY();
}
//编写中断回调函数,SIZE本次接收到的数据长度
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance==USART3)
    {
        //使用Size，只转发实际收到的字节，不要发满128,发送不定长数据
         HAL_UART_Transmit(&huart3,RS485_RxBuf,Size,HAL_MAX_DELAY);
         //开启接收到空闲中断
         HAL_UARTEx_ReceiveToIdle_IT(&huart3,RS485_RxBuf,RS485_RX_BUF_SIZE);
    }
}

void RS485_Send(uint8_t* pData,uint16_t size)
{
    HAL_UART_Transmit(&huart3,pData,size,HAL_MAX_DELAY);
    //等待发送完成，确保最后一个字节发送
    //== RESET：TC=0，还没发完，继续等；等到 TC=1，跳出循环
    while (__HAL_USART_GET_FLAG(&huart3,UART_FLAG_TC)==RESET);
    
}