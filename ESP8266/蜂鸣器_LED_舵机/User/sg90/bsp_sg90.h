#ifndef __BSP_SG90_H
#define __BSP_SG90_H

#include "main.h"

#define SG90_MIN  500
#define SG90_MAX  2500
#define SG90_DEFAULT_ANGLE  -90     // 舵机默认角度，初始化时为 -90°

void SG90_Init(void);
void SG90_SetAngle(int16_t angle_deg);

#endif /* __BSP_SG90_H */
