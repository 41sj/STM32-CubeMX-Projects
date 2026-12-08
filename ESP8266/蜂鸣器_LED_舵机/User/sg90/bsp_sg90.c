#include "sg90/bsp_sg90.h"

#include "tim/bsp_tim.h"

void SG90_Init(void)
{
    //初始化舵机对应的PWM（使用TIM3 CH3)
    SG90_PWM_Init();
    //启动TIM3-CH3-PWM-PB0
    HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3);
    //设置舵机默认角度
    SG90_SetAngle(SG90_DEFAULT_ANGLE);
}

void SG90_SetAngle(int16_t angle_deg)
{
    //限制角度阈值
    if(angle_deg<-90) angle_deg=-90;
    if(angle_deg>90) angle_deg=90;

    //将[-90, 90] 这个角度区间 → [500, 2500] 脉宽区间
    uint16_t sg90_angle=SG90_MIN+(angle_deg+90)*(SG90_MAX-SG90_MIN)/180;

    //设置PWM占空比
    __HAL_TIM_SetCompare(&htim3,TIM_CHANNEL_3,sg90_angle);
    HAL_Delay(300);
}