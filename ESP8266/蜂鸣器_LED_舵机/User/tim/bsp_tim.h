#ifndef __BSP_TIM_H
#define __BSP_TIM_H

#include "main.h"

extern TIM_HandleTypeDef htim3;


#define SG90_PWM_Pin GPIO_PIN_0
#define SG90_PWM_GPIO_Port GPIOB

void SG90_PWM_Init(void);
void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef* tim_pwmHandle);


#endif /* __BSP_TIM_H */
