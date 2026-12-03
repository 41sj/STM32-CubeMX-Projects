#ifndef BSP_RS485
#define BSP_RS485

#include "main.h"


extern UART_HandleTypeDef huart3;

/* -------------------- RS485 引脚定义 -------------------- */
/* TX 引脚 */
#define RS485_TX_Pin        GPIO_PIN_10
#define RS485_TX_GPIO_Port  GPIOB

/* RX 引脚 */
#define RS485_RX_Pin        GPIO_PIN_11
#define RS485_RX_GPIO_Port  GPIOB

/* DE/RE 引脚（方向控制） */
#define RS485_DIR_Pin       GPIO_PIN_8
#define RS485_DIR_GPIO_Port GPIOB

/* -------------------- RS485 接收缓冲区大小 -------------------- */
#define RS485_RX_BUF_SIZE    128                // 接收缓冲区长度，最多存128字节

/* -------------------- RS485 方向控制宏 -------------------- */
/* 切换到发送模式 */
#define RS485_DIR_TX()    HAL_GPIO_WritePin(RS485_DIR_GPIO_Port, RS485_DIR_Pin, GPIO_PIN_SET)
/* 切换到接收模式 */
#define RS485_DIR_RX()    HAL_GPIO_WritePin(RS485_DIR_GPIO_Port, RS485_DIR_Pin, GPIO_PIN_RESET)

/* -------------------- 函数声明 -------------------- */
void RS485_UART_Init(void);   // USART3串口初始化
void RS485_DIR_Init(void);    // DIR方向控制引脚GPIO初始化
void RS485_Init(void);        // RS485整体初始化（内部调用上面两个）
void RS485_Send(uint8_t *pData, uint16_t size);  // 发送函数

#endif /* BSP_RS485 */
