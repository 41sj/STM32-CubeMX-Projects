#include "main.h"
#include "led/bsp_led.h"
#include "dwt/bsp_dwt.h"
#include "usart/bsp_usart.h"
#include "i2c/bsp_i2c.h" 
#include "vl53l0x/bsp_i2c_vl53l0x.h"
#include "vl53l0x/app_vl53l0x.h"



void SystemClock_Config(void);

uint64_t begin=0;
uint64_t end=0;
uint64_t duration=0;
uint32_t task_us;


int main(void)
{

  HAL_Init();

  SystemClock_Config();
	
	LED_GPIO_Config();
	DWT_Init();//启动DWT计数器
	MX_USART1_UART_Init();//初始化串口

	VL53L0X_init(&vl53l0x_dev, 1); // 初始化VL53L0X传感器，使用高精度模式

  while (1)
  {
    if(VL53L0X_Task(&vl53l0x_dev) == VL53L0X_ERROR_NONE)
    {
        // 测量成功，处理测量结果
    }
    else
    {
        // 测量失败，处理错误
        printf("测量失败\r\n");
    }
    HAL_Delay(1000); // 延时1秒，避免过于频繁的测量
  }
}


void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef clkinitstruct = {0};
  RCC_OscInitTypeDef oscinitstruct = {0};
  
  /* Enable HSE Oscillator and activate PLL with HSE as source */
  oscinitstruct.OscillatorType  = RCC_OSCILLATORTYPE_HSE;
  oscinitstruct.HSEState        = RCC_HSE_ON;
  oscinitstruct.HSEPredivValue  = RCC_HSE_PREDIV_DIV1;
  oscinitstruct.PLL.PLLState    = RCC_PLL_ON;
  oscinitstruct.PLL.PLLSource   = RCC_PLLSOURCE_HSE;
  oscinitstruct.PLL.PLLMUL      = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&oscinitstruct)!= HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2 
     clocks dividers */
  clkinitstruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  clkinitstruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clkinitstruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clkinitstruct.APB2CLKDivider = RCC_HCLK_DIV1;
  clkinitstruct.APB1CLKDivider = RCC_HCLK_DIV2;  
  if (HAL_RCC_ClockConfig(&clkinitstruct, FLASH_LATENCY_2)!= HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }

}
void Error_Handler(void)
{
  while(1);
}
