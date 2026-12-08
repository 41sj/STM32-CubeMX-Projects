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
typedef struct
{
    char ssid[32];        // AP热点名称
    char pwd[32];         // AP热点密码
    uint8_t channel;      // 信道号，范围 1~13
    uint8_t encryption;   // 加密方式
                          // 0：OPEN 开放无密码
                          // 2：WPA_PSK
                          // 3：WPA2_PSK
                          // 4：WPA_WPA2_PSK
} ESP8266_APConfigTypeDef;



#define UART_RX_BUFF_LEN 512
/*********** 函数声明 ***********/
void ESP8266_GPIO_Init(void);
void ESP8266_Reset(void);
void UART_StartReceive(void);
void ESP8266_Init(void);
void ESP8266_SendString(char *str);
uint8_t ESP8266_Cmd(const char *cmd);
uint8_t ESP8266_Test(void);
uint8_t ESP8266_SoftReset_WaitReady(void);
uint8_t ESP8266_SetMode(ENUM_Net_ModeTypeDef mode);
uint8_t ESP8266_AP_ConfigStruct(ESP8266_APConfigTypeDef *config);
uint8_t ESP8266_WaitClientIP(char *client_ip, uint32_t timeout_ms);
uint8_t ESP8266_SetConnMode(ENUM_ConnModeTypeDef mode);
uint8_t ESP8266_UDP_Connect(const char *ip, uint16_t localPort, uint16_t remotePort);
uint8_t ESP8266_GetLocalIP_NoWaitOK(char *ip_buf);
uint8_t ESP8266_SetTransparentMode(ENUM_TransparentModeTypeDef mode);
uint8_t ESP8266_SetSendMode(void);




#endif /* __BSP_ESP8266_H */
