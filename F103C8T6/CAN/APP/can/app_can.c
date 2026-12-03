#include "can/app_can.h"

#include "key/bsp_key.h"
#include "led/bsp_led.h"
#include "can/bsp_can.h"


void CAN_Task(void)
{
    static uint8_t key1_last_state=0;//记录上一次KEY1状态，防止重复触发
    uint8_t txData[8]={0,1,2,3,4,5,6,7};

    if (KEY1_READ()&&!key1_last_state)//检测按键按下且不重复
    {
        key1_last_state=1;

        //蓝灯亮，表示发送
        B_LED_ON_ONLY();
        CAN_Send(0x123,txData,8);

        printf("数据长度：%d字节 \r\n",8);
        printf("数据内容：");
        for (uint8_t i = 0; i < 8; i++)
        {
            printf("%02X ",txData[i]);
        }
        printf("\r\n");
        G_LED_ON_ONLY();//绿灯亮，表示发送完成,回到正常状态
    }
    else if(!KEY1_READ()&&key1_last_state)//按键松开，更新状态
    {
        key1_last_state=0;
    }
    

}