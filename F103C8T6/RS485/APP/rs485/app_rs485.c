#include "rs485/app_rs485.h"

#include "key/bsp_key.h"
#include "rs485/bsp_rs485.h"
#include "usart/bsp_usart.h"
#include "led/bsp_led.h"

void RS485_Task(void)
{
    //记录key1上次状态，防止重复触发,未按下为0
    static uint8_t key1_last_status=0;

    if(KEY1_READ()&&!key1_last_status)
    {
        key1_last_status=1;

        //切换到发送模式
        RS485_DIR_TX();
        //发送蓝灯亮
        B_LED_ON_ONLY();
        uint8_t txData[]="Hello,RS485!!!";
         //C 语言里，双引号字符串末尾会自动藏一个 \0 结束符。
        RS485_Send(txData,sizeof(txData)-1);
       
        //切换到接收模式
        RS485_DIR_RX();
        //接收绿灯亮
        G_LED_ON_ONLY();
    }
    else if (!KEY1_READ()&&key1_last_status)//按键松开
    {
        key1_last_status=0;
    }
}
