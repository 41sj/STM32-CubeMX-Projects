#include "esp8266/app_esp8266.h"

#include "esp8266/bsp_esp8266.h"
#include "beep/bsp_beep.h"
#include "sg90/bsp_sg90.h"
#include "led/bsp_led.h"

extern volatile bool ESP_RX_Complete ;    // ESP8266 接收完成标志（UART/ DMA 发送完成后置位）
extern char ESP8266_CmdBuf[ESP_CMD_BUF_LEN];
extern uint8_t ESP8266_RxBuff[UART_RX_BUFF_LEN];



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

    // 连接指定 WiFi,注意这里是0运行正常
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

    printf("\r\n==================== ESP8266 透传控制命令 ====================\r\n");
    printf("BEEP        -> 蜂鸣器响 1 秒\r\n");
    printf("LED_ON      -> RGB 三色灯全亮\r\n");
    printf("LED_OFF     -> RGB 三色灯全灭\r\n");
    printf("SG90:x      -> 舵机转到指定角度（范围 -90~90）\r\n");
    printf("==============================================================\r\n\r\n");

    // 清空接收缓冲区，防止残留数据影响后续命令检测
    memset(ESP8266_RxBuff, 0, UART_RX_BUFF_LEN);

}

//透传模式下解析命令并执行
void ESP8266_TransparentTask(void)
{
    if(ESP_RX_Complete==1)//串口DMA接收到一帧数据
    {
        ESP_RX_Complete=0;
        char*cmd=ESP8266_CmdBuf;
        //去除首尾空格回车换行
        while(*cmd==' '||*cmd=='\r'||*cmd=='\n')
        {
            cmd++;
        }
        if(strlen(cmd)==0)return;
        //命令解析
        if(strstr(ESP8266_CmdBuf,"BEEP")!=NULL)
        {
            printf("【CMD】蜂鸣器响1s \r\n");
            BEEP_Beep1s();
        }
        else if(strstr(ESP8266_CmdBuf,"LED_ON")!=NULL)
        {
            printf("【CMD】LED全亮 \r\n");
            RGB_ALL_ON();
        }
        else if(strstr(ESP8266_CmdBuf,"LED_OFF")!=NULL)
        {
            printf("【CMD】LED全灭 \r\n");
            RGB_ALL_OFF();
        }
        else if(strstr(ESP8266_CmdBuf,"SG90:")!=NULL)
        {
            int angle=0;
            if(sscanf(ESP8266_CmdBuf,"SG90:%d",&angle)==1)
            {
                if (angle < -90 || angle > 90)
                    {
                        // 舵机角度超出范围
                        printf("[CMD] 舵机角度超出范围：%d°，有效范围 -90° ~ +90°\r\n", angle);
                    }
                    else
                    {
                        // 设置舵机角度
                        printf("[CMD] 舵机转动到 %d°\r\n", angle);
                        SG90_SetAngle(angle);
                    }
            }
            else
            {
                //处理未知命令
                printf("【CMD】未知命令:%s \r\n",ESP8266_CmdBuf);
            }
            //清空命令缓冲区
            memset(ESP8266_CmdBuf,0,ESP_CMD_BUF_LEN);
        }
    }
}