#ifndef __BSP_CAN_H
#define __BSP_CAN_H

#include "main.h"

#define CAN_RX_Pin GPIO_PIN_11        // CAN接收引脚 PA11
#define CAN_RX_GPIO_Port GPIOA        // CAN接收所在端口
#define CAN_TX_Pin GPIO_PIN_12        // CAN发送引脚 PA12
#define CAN_TX_GPIO_Port GPIOA        // CAN发送所在端口

extern CAN_HandleTypeDef hcan;      // CAN外设句柄
extern uint8_t CAN_RxBuf[8];        // 接收缓冲区，最多存8字节CAN数据

void CAN_Config(void);
void CAN_Filter_Config(void);
void CAN_Init(void);
void CAN_Send(uint32_t StdId, uint8_t *pData, uint8_t Len);
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan);


#endif /* __BSP_CAN_H */
