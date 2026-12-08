#ifndef __APP_ESP8266_H
#define __APP_ESP8266_H

#include "main.h"

/******************** 用户需要设置的参数 ********************/
#define MACUSER_ESP8266_AP_SSID        "ESP8266"    // AP 热点名称
#define MACUSER_ESP8266_AP_PWD         "12345678"    // AP 热点密码
#define MACUSER_ESP8266_AP_CHANNEL    1              // AP 信道号 (1~13)
#define MACUSER_ESP8266_AP_ENCRYPT    3              // AP 加密方式 (0:OPEN, 2:WPA_PSK, 3:WPA2_PSK, 4:WPA_WPA2_PSK)

#define ESP8266_CLIENT_WAIT_TIMEOUT_MS 60000             // 等待客户端连接超时时间，单位毫秒
#define ESP8266_LOCAL_UDP_PORT         8080              // ESP8266 本地 UDP 端口
#define ESP8266_REMOTE_UDP_PORT        6060              // 手机/客户端 UDP 端口

void ESP8266_Task(void);


#endif /* __APP_ESP8266_H */
