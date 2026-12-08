#ifndef __APP_ESP8266_H
#define __APP_ESP8266_H

#include "main.h"

/************************ 用户需要设置的参数 ************************/
#define macUser_ESP8266_ApSsid        "vivo X200s"          // 要连接的热点名称
#define macUser_ESP8266_ApPwd         "qazwsxedc"          // 热点密码

#define macUser_ESP8266_TcpServer_IP  "192.168.86.202"   // TCP服务器IP
#define macUser_ESP8266_TcpServer_Port 6666             // TCP服务器端口

void ESP8266_Task(void);
void ESP8266_TransparentTask(void);


#endif /* __APP_ESP8266_H */
