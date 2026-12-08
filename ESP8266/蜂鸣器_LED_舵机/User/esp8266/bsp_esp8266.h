#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H


#include "main.h"

#define ESP8266_IO_Pin GPIO_PIN_8
#define ESP8266_IO_GPIO_Port GPIOB
#define ESP8266_RST_Pin GPIO_PIN_9
#define ESP8266_RST_GPIO_Port GPIOB

typedef enum{
    STA,        // 站点模式（Station），ESP8266 作为客户端连接 WiFi
    AP,         // 接入点模式（Access Point），ESP8266 作为热点
    STA_AP      // 站点+接入点模式，同时作为客户端和热点
} ENUM_Net_ModeTypeDef;
typedef enum {
    SINGLE_CONN = 0,  // 单连接模式，一次只能建立一个 TCP/UDP 连接
    MULTI_CONN  = 1   // 多连接模式，可同时建立多个 TCP/UDP 连接
} ENUM_ConnModeTypeDef;
typedef enum {
    TRANSPARENT_OFF = 0,   // 普通模式
    TRANSPARENT_ON  = 1    // 透传模式
} ENUM_TransparentModeTypeDef;




#define UART_RX_BUFF_LEN 512
#define ESP_CMD_BUF_LEN 64


/************************ 函数声明 ************************/
/************ 函数声明 ************/
void ESP8266_GPIO_Init(void);
void ESP8266_Reset(void);
void UART_StartReceive(void);
void ESP8266_Init(void);
void ESP8266_SendString(char *str);
uint8_t ESP8266_Cmd(const char *cmd);
uint8_t ESP8266_Test(void);
uint8_t ESP8266_SoftReset_WaitReady(void);
uint8_t ESP8266_SetMode(ENUM_Net_ModeTypeDef mode);
uint8_t ESP8266_SetConnMode(ENUM_ConnModeTypeDef mode);
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *password);
uint8_t ESP8266_ConnectTCPServer(const char *ip, uint16_t port, uint8_t conn_id);
uint8_t ESP8266_SetTransparentMode(ENUM_TransparentModeTypeDef mode);
uint8_t ESP8266_SetSendMode(void);




#endif /* __BSP_ESP8266_H */
