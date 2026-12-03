#include "can/bsp_can.h"

#include "usart/bsp_usart.h"
#include "led/bsp_led.h"

CAN_HandleTypeDef hcan;
uint8_t CAN_RxBuf[8];  

// CAN1初始化函数
void CAN_Config(void)
{
  hcan.Instance = CAN1;                          // 选择外设CAN1
  hcan.Init.Prescaler = 4;                       // 分频系数4，PCLK1=36M → 36/4=9M TQ时钟
  hcan.Init.Mode = CAN_MODE_NORMAL;              // 正常收发模式，不是回环静默
  hcan.Init.SyncJumpWidth = CAN_SJW_1TQ;         // 同步跳变宽度1个TQ
  hcan.Init.TimeSeg1 = CAN_BS1_5TQ;              // 时间段1 5TQ
  hcan.Init.TimeSeg2 = CAN_BS2_3TQ;              // 时间段2 3TQ
  hcan.Init.TimeTriggeredMode = DISABLE;         // 关闭时间触发模式
  hcan.Init.AutoBusOff = ENABLE;                 // 自动恢复总线离线
  hcan.Init.AutoWakeUp = ENABLE;                 // 总线唤醒自动退出睡眠
  hcan.Init.AutoRetransmission = ENABLE;         // 发送失败自动重发
  hcan.Init.ReceiveFifoLocked = DISABLE;         // FIFO满了可以覆盖旧数据
  hcan.Init.TransmitFifoPriority = DISABLE;     // 按报文入队顺序发送，不按优先级
  if (HAL_CAN_Init(&hcan) != HAL_OK)             // 底层初始化
  {
    Error_Handler();
  }
}

// CAN底层引脚、时钟、中断初始化
void HAL_CAN_MspInit(CAN_HandleTypeDef* canHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(canHandle->Instance == CAN1)
  {
    __HAL_RCC_CAN1_CLK_ENABLE();                 // 开启CAN1外设时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();               // 开启GPIOA时钟

    // PA11 CAN_RX
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // PA12 CAN_TX 复用推挽输出
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 开启CAN RX0中断（USB低优先级共用通道）
    HAL_NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
  }
}

// CAN反初始化，释放引脚、关闭时钟和中断
void HAL_CAN_MspDeInit(CAN_HandleTypeDef* canHandle)
{
  if(canHandle->Instance == CAN1)
  {
    __HAL_RCC_CAN1_CLK_DISABLE();               // 关闭CAN时钟
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_11 | GPIO_PIN_12); // 释放PA11 PA12
    HAL_NVIC_DisableIRQ(USB_LP_CAN1_RX0_IRQn);   // 关闭接收中断
  }
}

//CAN接收滤波器参数，决定哪些报文能进来，这里仅允许接收标准ID为0X123的消息
void CAN_Filter_Config(void)
{
  CAN_FilterTypeDef can_filter = {0};                // 定义CAN过滤器结构体并清零

  can_filter.FilterBank = 0;                          // 使用第0个过滤器组
  can_filter.FilterMode = CAN_FILTERMODE_IDMASK;      // 掩码模式，ID和掩码配合匹配
  can_filter.FilterScale = CAN_FILTERSCALE_32BIT;     // 采用32位过滤器

  can_filter.FilterIdHigh = (0x123 << 5);             // 标准帧ID 0x123，左移5位放到对应位置
  can_filter.FilterIdLow = 0x0000;                    // 标准帧下低16位填0

  can_filter.FilterMaskIdHigh = (0x7FF << 5);         // 掩码0x7FF，11位标准ID全部严格比对
  can_filter.FilterMaskIdLow = 0x0000;                // 低16位掩码为0

  can_filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;// 匹配成功的报文存入FIFO0
  can_filter.FilterActivation = ENABLE;               // 激活该过滤器

  if (HAL_CAN_ConfigFilter(&hcan, &can_filter) != HAL_OK) // 下发过滤器配置
  {
    Error_Handler();                                  // 配置出错进入错误处理
  }
}

void CAN_Init(void)
{
  CAN_Config();
  CAN_Filter_Config();

  //启动CAN外设
  HAL_CAN_Start(&hcan);
  //激活接收中断（FIFO0消息挂起中断），一旦有消息接收就触发中断
  HAL_CAN_ActivateNotification(&hcan,CAN_IT_RX_FIFO0_MSG_PENDING);

  //工作模式下仅绿灯亮
  G_LED_ON_ONLY();
}

//接收FIFO0的消息回调函数
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  CAN_RxHeaderTypeDef rxHeader={0};

  // 把 FIFO0 里收到的报文读到 rxHeader（报文头）+ CAN_RxBuf（数据）
  HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, CAN_RxBuf);

  printf("\r\n ==================== \r\n");
  printf("CAN 接收到数据：\r\n");

  // 判断是标准帧还是扩展帧，打印 ID
  if (rxHeader.IDE == CAN_ID_STD)
    printf("标准帧 ID: 0x%03X\r\n", rxHeader.StdId);
  else
    printf("扩展帧 ID: 0x%08X\r\n", rxHeader.ExtId);

  // 判断是数据帧 / 远程帧
  printf("帧类型：%s\r\n", (rxHeader.RTR == CAN_RTR_DATA) ? "数据帧" : "远程帧");
  printf("数据长度：%d 字节\r\n", rxHeader.DLC);

  printf("数据内容：");
  for (uint8_t i = 0; i < rxHeader.DLC; i++)
  {
    printf("%02X ", CAN_RxBuf[i]);
  }
  printf("\r\n====================\r\n");
}

void CAN_Send(uint32_t StdId, uint8_t *pData, uint8_t Len)
{
  CAN_TxHeaderTypeDef txHeader;   // CAN发送报文头结构体
  uint32_t txMailbox;            // 用来接收分配到的发送邮箱号

  txHeader.StdId = StdId;        // 填入标准帧ID（11位）,这里用0X123
  txHeader.IDE = CAN_ID_STD;     // 标记：标准帧
  txHeader.RTR = CAN_RTR_DATA;   // 标记：数据帧（不是远程帧）
  txHeader.DLC = Len;             // 数据长度，CAN 2.0 范围 0~8

  // 把报文放进发送邮箱，底层自动发送
  if (HAL_CAN_AddTxMessage(&hcan, &txHeader, pData, &txMailbox) == HAL_OK)
  {
    printf("CAN 发送数据成功!\r\n");
    printf("发送的报文信息如下：\r\n");
    printf("标准 ID: 0x%03X\r\n", txHeader.StdId);
    printf("帧类型：%s\r\n", (txHeader.RTR == CAN_RTR_DATA) ? "数据帧" : "远程帧");
  }
}

