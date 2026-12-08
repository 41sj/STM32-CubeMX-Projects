#include "esp8266/bsp_esp8266.h"

#include "usart/bsp_usart.h"

uint8_t Debug_RxBuff[UART_RX_BUFF_LEN];
uint8_t ESP8266_RxBuff[UART_RX_BUFF_LEN];


//volatile：这个变量的值可能被中断、DMA、硬件自动修改，不要把它优化掉、不要一直读寄存器缓存。
volatile bool ESP_RX_Complete = 0;    // ESP8266 接收完成标志（UART/ DMA 发送完成后置位）
volatile bool ESP_TX_Complete = 0;    // ESP8266 发送完成标志（UART 发送完成后置位）

volatile bool ESP8266_TransparentMode = 0;    // 0-关闭回显 1-透传模式下开启回显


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
    //数据到达
    ESP_RX_Complete=1;

    if(ESP8266_TransparentMode==1)//将ESP8266数据发到上位机
    {
      HAL_UART_Transmit_IT(&huart1,ESP8266_RxBuff,Size);
    }

    // 重新开启：DMA + 空闲接收下一帧
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, ESP8266_RxBuff, UART_RX_BUFF_LEN);
  }
}
//UART发送完成回调
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  if(huart->Instance==USART3)//ESP8266发送完成
  {
    ESP_TX_Complete=1;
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

  UART_StartReceive();      // 启动串口接收任务
}

//向ESP8266发送数据（常用于AT指令）
void ESP8266_SendString(char* str)
{
  //中断发送
  HAL_UART_Transmit_IT(&huart3,(uint8_t*)str,strlen(str));
}
//发送AT指令到ESP8266并等待发送完成
uint8_t ESP8266_Cmd(const char* cmd)
{
  //初始化标志位
  ESP_RX_Complete=0;
  ESP_TX_Complete=0;

  //清空接收缓冲区,防止数据残留，在发 AT、等 ESP 回复的流程里，只关心 ESP 的接收缓存。
  memset(ESP8266_RxBuff,0,UART_RX_BUFF_LEN);
  //格式化AT指令，在末尾添加换行回车
  char buf[128];
  //拼接字符串
  snprintf(buf,sizeof(buf),"%s\r\n",cmd);

  //发送指令到ESP8266
  ESP8266_SendString(buf);

  //等待发送完成
  uint32_t tick_start=HAL_GetTick();
  
  //发送中，标志位为0
  while(!ESP_TX_Complete)
  {
    if(HAL_GetTick()-tick_start>100)
    {
      return 0;//发送超时，失败
    }
  }

  return 1;//发送完成
}


//封装指令
//测试是否可用
uint8_t ESP8266_Test(void)
{
  // 发送AT指令，如果发送失败直接返回0
  if (!ESP8266_Cmd("AT")) 
    return 0;

  // 记录发送指令后的起始时间
  uint32_t t = HAL_GetTick();
  // 在1500ms总超时范围内持续轮询
  while (HAL_GetTick() - t < 1500)
  {
    // 判断是否收到一帧串口数据（空闲中断置位）
    if (ESP_RX_Complete)
    {
      ESP_RX_Complete = 0;                     // 清除接收完成标志，等待下一帧
      ESP8266_RxBuff[UART_RX_BUFF_LEN - 1] = '\0'; // 缓冲区末尾强制加结束符，防止strstr越界
      // 查找缓冲区里是否包含"OK"，找到就返回成功
      if (strstr((char *)ESP8266_RxBuff, "OK") != NULL)
        return 1;
    }
  }
  // 超时时间到，仍然没有收到OK，返回失败
  return 0;
}


//ESP8266 软件复位 + 等待模块输出
uint8_t ESP8266_SoftReset_WaitReady(void)
{
  //发送AT+RST指令，失败返回0结束
  if(!ESP8266_Cmd("AT+RST"))
    return 0;

  
  uint32_t tick_start=HAL_GetTick();
  //等待复位中
  while(HAL_GetTick()-tick_start<3000)
  {
  // 收到一帧数据才判断
    if(ESP_RX_Complete)
    {
      ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
      if(strstr((char*)ESP8266_RxBuff,"ready")!=NULL)
      {
        //未匹配到ready，清除标志位，继续等待
        ESP_RX_Complete=0;
        return 1;
      }
      
    }
  }
    return 0;//超时失败
}

//设置工作模式
uint8_t ESP8266_SetMode(ENUM_Net_ModeTypeDef mode)
{
  char* cmd;//定义AT字符串指令
  switch (mode)
  {
  case STA:
    cmd="AT+CWMODE=1";
    break;
  case AP:
    cmd="AT+CWMODE=2";
    break;
  case STA_AP:
    cmd="AT+CWMODE=3";
    break;
  default:
    return 0;
  }

  if(!ESP8266_Cmd(cmd))
    return 0;//发送失败

  uint32_t tick_start=HAL_GetTick();
  while(!ESP_RX_Complete)
  {
    if(HAL_GetTick()-tick_start>1000)
      return 0;
  }
  //确保\0结尾
    ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
    if(strstr((char*)ESP8266_RxBuff,"OK"))
    {
      return 1;
    }
    return 0;
}
//设置连接模式
uint8_t ESP8266_SetConnMode(ENUM_ConnModeTypeDef mode)
{
  char* cmd;//定义AT字符串指令
  if(mode==SINGLE_CONN)
    cmd="AT+CIPMUX=0";//单连接
  else
    cmd="AT+CIPMUX=1";//多连接

  if(!ESP8266_Cmd(cmd))
    return 0;//发送失败

  uint32_t tick_start=HAL_GetTick();
  while(!ESP_RX_Complete)
  {
    if(HAL_GetTick()-tick_start>1000)
      return 0;
  }
  //确保\0结尾
    ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
    if(strstr((char*)ESP8266_RxBuff,"OK"))
    {
      return 1;
    }
    return 0;
}

uint8_t ESP8266_AP_ConfigStruct(ESP8266_APConfigTypeDef* config)
{
  char cmd[128];
  //格式化AT指令
  snprintf(cmd,sizeof(cmd),"AT+CWSAP=\"%s\",\"%s\",%d,%d",
  config->ssid,config->pwd,config->channel,config->encryption);

  if(!ESP8266_Cmd(cmd))return 0;
  uint32_t tick_start=HAL_GetTick();
  while(HAL_GetTick()-tick_start<2000)
  {
    if(ESP_RX_Complete)
    {
      ESP_RX_Complete=0;
      ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
      if(strstr((char*)ESP8266_RxBuff,"OK")!=NULL)
      {
        return 1;
      }
    }
  }
  return 0;
}

//等待ESP8266的AP客户端并获取IP，clien_ip存储客户端IP地址缓冲区
uint8_t ESP8266_WaitClientIP(char* client_ip,uint32_t timeout_ms)
{
  uint32_t tick_start=HAL_GetTick();
  while(HAL_GetTick()-tick_start<timeout_ms)
  {
    //判断是否接收到数据
    if(ESP_RX_Complete)
    {
      ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
      //检查是否有客户端连接提示“+DIST_STA_IP:"
      if(strstr((char*)ESP8266_RxBuff,"+DIST_STA_IP:"))
      {
        //定位到mac地址的末尾
      char *p_mac_end = strchr((char *)ESP8266_RxBuff, ',');
        if(p_mac_end)
        {
          char* p_ip_start=strchr(p_mac_end,'"');
          if(p_ip_start)
          {
            p_ip_start++;//跳过引号，获取数据
            char* p_ip_end=strchr(p_ip_start,'"');//获取到结束的那个引号
            if(p_ip_end&&(p_ip_end-p_ip_start)<16)
            {
              strncpy(client_ip,p_ip_start,p_ip_end-p_ip_start);
              client_ip[p_ip_end-p_ip_start]='\0';
              //清 0，不然这个标志一直挂着，后面会乱重复解析：
              ESP_RX_Complete=0;
              return 1;
            }
          }
          
        }
      }
      ESP_RX_Complete=0;//不是目标报文，清空继续等
    }
  }
  return 0;
}

/**
 * @brief  通过 ESP8266 建立 UDP 连接（单连接模式）
 * @param  ip: 远程服务器 IP 地址，const只是读 ip 字符串，不会修改它里面的内容
 * @param  localPort: 本地端口号
 * @param  remotePort: 远程端口号
 * @retval 1 表示成功建立 UDP 连接，0 表示失败
 */
uint8_t ESP8266_UDP_Connect(const char* ip,uint16_t localPort,uint16_t remotePort)
{
  //拼接UDP连接指令（单连接），最后一位0代表收到数据，不更改远端目标
  char cmd[128];
  snprintf(cmd,sizeof(cmd),"AT+CIPSTART=\"UDP\",\"%s\",%d,%d,0",ip,remotePort,localPort);

  if(!ESP8266_Cmd(cmd)) return 0;
  uint32_t tick_start=HAL_GetTick();
  while ((HAL_GetTick()-tick_start<3000))
  {
    if(ESP_RX_Complete)
    {
      ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
      if(strstr((char*)ESP8266_RxBuff,"OK"))
      {
        ESP_RX_Complete = 0;   // 收到 OK 再清标志
        return 1;
      }
      //清空接收完成标志，等待下一条消息
      ESP_RX_Complete=0;
    }
  }
  return 0;//超时未收到“OK”，UDP连接失败
}

//查询本机IP地址，ip_buf——用来存储IP地址的缓冲区,不等待OK固定等待1s
uint8_t ESP8266_GetLocalIP_NoWaitOK(char* ip_buf)
{
  //发送查询IP的AT指令
  if(!ESP8266_Cmd("AT+CIPAP?")) return 0;
  uint32_t tick_start=HAL_GetTick();
  while ((HAL_GetTick()-tick_start<3000))
  {
    if(ESP_RX_Complete)
    {
      ESP8266_RxBuff[UART_RX_BUFF_LEN-1]='\0';
      //strstr 找到第一个 " 的位置,这里查询字符串要转义
      char* p1=strstr((char*)ESP8266_RxBuff,"\"");
      if(p1)
      {
        p1++;
        //这里strchr查询单字符不用转义
        char*p2=strchr(p1,'"');
        if(p2&&(p2-p1)<16)
        {
          strncpy(ip_buf,p1,p2-p1);
          ip_buf[p2-p1]='\0';
          ESP_RX_Complete=0;
          return 1;
        }
      }
      //清空接收完成标志，等待下一条消息
      ESP_RX_Complete=0;
    }
  }
        return 0;
}


//设置透传模式
uint8_t ESP8266_SetTransparentMode(ENUM_TransparentModeTypeDef mode)
{
  char* cmd;
  if(mode==TRANSPARENT_OFF)
    cmd="AT+CIPMODE=0";//关闭透传
  else
    cmd="AT+CIPMODE=1";

  if(!ESP8266_Cmd(cmd))return 0;
  
  /* 获取当前系统时间，用于超时判断 */
  uint32_t tick_start = HAL_GetTick();
  /* 等待接收完成，超时 1 秒返回失败 */
  while(!ESP_RX_Complete)
  {
      if(HAL_GetTick() - tick_start > 1000)
          return 0;
  }

  /* 确保接收缓冲字符串以 '\0' 结尾 */
  ESP8266_RxBuff[UART_RX_BUFF_LEN - 1] = '\0';

  /* 判断返回是否包含 "OK"，包含则表示设置成功 */
  if(strstr((char *)ESP8266_RxBuff, "OK") != NULL)
  {
      return 1;
  }
  return 0;
}

//设置为发送数据模式
uint8_t ESP8266_SetSendMode(void)
{
  if(!ESP8266_Cmd("AT+CIPSEND"))return 0;
  
  /* 获取当前系统时间，用于超时判断 */
  uint32_t tick_start = HAL_GetTick();
  /* 等待接收完成，超时 1 秒返回失败 */
  while(!ESP_RX_Complete)
  {
      if(HAL_GetTick() - tick_start > 1000)
          return 0;
  }

  /* 确保接收缓冲字符串以 '\0' 结尾 */
  ESP8266_RxBuff[UART_RX_BUFF_LEN - 1] = '\0';

  /* 判断返回是否包含 "OK"，包含则表示设置成功 */
  if(strstr((char *)ESP8266_RxBuff, "OK") != NULL)
  {
      ESP8266_TransparentMode=1;
      return 1;
  }
  return 0;
}