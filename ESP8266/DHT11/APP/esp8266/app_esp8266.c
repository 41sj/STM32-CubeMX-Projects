#include "esp8266/app_esp8266.h"

#include "esp8266/bsp_esp8266.h"
#include "dht11/bsp_dht11.h"

DHT11_DATA_TYPEDEF dht11_data;


/**
 * @brief  ESP8266 任务函数
 * @note   完成 ESP8266 上电初始化、模式设置、Wi?Fi 连接、TCP 连接及透传模式配置
 * @retval 无
 */
void ESP8266_Task(void)
{
    // 打印初始化提示信息
    printf(">>> ESP8266 上电初始化...\r\n");

    ESP8266_Init();                          // 初始化 ESP8266 模块及相关外设
    printf(">>> ESP8266 已初始化并开启接收\r\n");

    // 软件复位 ESP8266，并等待 ready
    printf(">>> ESP8266 软件复位中...\r\n");
    if(ESP8266_SoftReset_WaitReady())        // 软件复位并等待 ready
        printf(">>> ESP8266 复位完成，ready 已收到\r\n");
    else
    {
        printf(">>> ESP8266 复位超时！\r\n");
        return;                              // 复位失败则退出任务
    }

    // 测试 ESP8266 模块是否可用
    if(ESP8266_Test())
        printf(">>> ESP8266 模块测试通过\r\n");
    else
    {
        printf(">>> ESP8266 模块不可用！\r\n");
        return;                              // 模块不可用则退出任务
    }

    // 设置工作模式为 STA
    if(ESP8266_SetMode(STA))
        printf(">>> ESP8266 已设置为 STA 模式\r\n");
    else
    {
        printf(">>> 设置工作模式失败！\r\n");
        return;                              // 设置失败则退出任务
    }

    // 设置单连接模式
    if(ESP8266_SetConnMode(SINGLE_CONN))
        printf(">>> ESP8266 单连接模式已设置\r\n");
    else
    {
        printf(">>> 设置连接模式失败！\r\n");
        return;                              // 设置失败则退出任务
    }

    // 连接指定 Wi?Fi,注意这里是0运行正常
    if(!ESP8266_ConnectWiFi(macUser_ESP8266_ApSsid, macUser_ESP8266_ApPwd))
        printf(">>> WiFi 已连接\r\n");
    else
    {
        printf(">>> WiFi 连接失败！\r\n");
    }

    // 连接 TCP 服务器
    if(ESP8266_ConnectTCPServer(macUser_ESP8266_TcpServer_IP,macUser_ESP8266_TcpServer_Port,0))
    {
        printf(">>> 已连接到TCP服务器 \r\n");
    }
    else
    {
        printf(">>> 连接 TCP 服务器失败！\r\n");
        return;                              // 连接失败则退出任务
    }

    // 设置透传模式
    if(ESP8266_SetTransparentMode(TRANSPARENT_ON))
        printf(">>> ESP8266 已开启透传模式\r\n");
    else
    {
        printf(">>> 设置透传模式失败！\r\n");
        return;
    }

    // 设置 ESP8266 进入发送数据模式
    if(ESP8266_SetSendMode())
        printf(">>> ESP8266 已进入发送数据模式\r\n");
    else
    {
        printf(">>> 设置发送数据模式失败！\r\n");
        return;
    }
}


void ESP8266_SendSensorData_Task(void)
{
    char send_buf[128];
    //读取dht11传感器数据
    if(DHT11_ReadData(&dht11_data)==HAL_OK)
    {
        uint8_t humi_int=dht11_data.humi_int;
        uint8_t humi_deci=dht11_data.humi_deci;
        uint8_t temp_int=dht11_data.temp_int;
        uint8_t temp_deci=dht11_data.temp_deci;
        //拼接温湿度数据到发送缓冲区
        snprintf(send_buf,sizeof(send_buf),
                "湿度：%s%d.%d，温度：%s%d.%d",
                (humi_deci)&0x80?"-":"",humi_int,humi_deci,
                (temp_deci)&0x80?"-":"",temp_int,temp_deci
                );
        //通过ESP8266透传发送
        ESP8266_SendString(send_buf);
    }
    HAL_Delay(1000);
}