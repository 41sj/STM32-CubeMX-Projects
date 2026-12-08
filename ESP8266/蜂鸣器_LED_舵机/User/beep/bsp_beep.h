#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "main.h"

#define ON  1
#define OFF 0

#define BEEP_Pin GPIO_PIN_6
#define BEEP_GPIO_Port GPIOA

void BEEP_GPIO_Init(void);
void BEEP_SetState(uint8_t state);
void BEEP_Beep1s(void);

#endif /* __BSP_BEEP_H */
