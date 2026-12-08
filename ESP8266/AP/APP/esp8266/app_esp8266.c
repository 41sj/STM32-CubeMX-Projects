#include "esp8266/app_esp8266.h"

#include "esp8266/bsp_esp8266.h"

// 配置 AP 热点
ESP8266_APConfigTypeDef apConfig = {
    .ssid = MACUSER_ESP8266_AP_SSID,        // AP 名称
    .pwd = MACUSER_ESP8266_AP_PWD,          // AP 密码
    .channel = MACUSER_ESP8266_AP_CHANNEL, // AP 信道
    .encryption = MACUSER_ESP8266_AP_ENCRYPT // 加密方式
};


/**
 * @brief  ESP8266 任务函数
 * @note   完成 ESP8266 上电初始化、模式设置、Wi?Fi 连接、TCP 连接及透传模式配置
 * @retval 无
 */
void ESP8266_Task(void)
{
    char client_ip[16];//存储客户端IP
    char esp_ip[16];//存储ESP本机IP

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

    // 设置工作模式为 AP
    if(ESP8266_SetMode(AP))
        printf(">>> ESP8266 已设置为 AP 模式\r\n");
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

    // 配置 AP 参数（SSID、密码、信道、加密方式）
    if(ESP8266_AP_ConfigStruct(&apConfig))
        printf(">>> ESP8266 AP 配置成功\r\n");
    else
    {
        printf(">>> ESP8266 AP 配置失败!\r\n");
        return;
    }

    // 打印等待客户端连接提示信息
    printf(">>> 当前 ESP8266 已开启 AP 热点\r\n");
    printf(">>> WIFI 名称: %s  WIFI 密码: %s\r\n", MACUSER_ESP8266_AP_SSID, MACUSER_ESP8266_AP_PWD);
    printf(">>> 正在等待客户端连接，最长等待 60 秒...\r\n");

    // 等待客户端连接并获取客户端 IP
    if(ESP8266_WaitClientIP(client_ip, ESP8266_CLIENT_WAIT_TIMEOUT_MS)) // 等待 60 秒
        printf(">>> 客户端已连接，IP: %s\r\n", client_ip);
    else
    {
        printf(">>> 等待客户端连接超时!\r\n");
        return;
    }

    // 开启 UDP 连接
    if(ESP8266_UDP_Connect(client_ip, ESP8266_LOCAL_UDP_PORT, ESP8266_REMOTE_UDP_PORT))
    {
        printf(">>> UDP 连接已建立\r\n");
        // 查询 ESP8266 本机 IP（固定等待 1 秒，不检查 OK）
        if(ESP8266_GetLocalIP_NoWaitOK(esp_ip))
            printf(">>> ESP8266 UDP 本机地址: %s, 端口: %d\r\n", esp_ip, ESP8266_LOCAL_UDP_PORT);
        else
            printf(">>> 获取 ESP8266 本机 IP 失败!\r\n");
    }
    else
    {
        printf(">>> UDP 连接失败!\r\n");
        return;
    }

    HAL_Delay(100); // 等待UDP传输稳定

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
