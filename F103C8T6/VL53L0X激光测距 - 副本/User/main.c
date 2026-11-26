#include "main.h"
#include "led/bsp_led.h"
#include "dwt/bsp_dwt.h"
#include "usart/bsp_usart.h"
#include "i2c/bsp_i2c.h" 
#include "oled/bsp_i2c_oled.h"
#include "max30102/app_max30102.h"
#include "max30102/max30102_fir.h"
#include "max30102/bsp_max30102.h"
#include "max30102/max30102_fir.h"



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

	MAX30102_Init();
	MAX30102_FIR_Init();

	
	printf("\r\n欢迎使用心率血氧检测模块！\r\n");
	printf("\r\n请将指尖轻贴在心率血氧检测模块上，使其完全覆盖模块检测区");
	printf("\n当绿灯亮则代表正在读取中，稍等片刻串口将会打印数据");
	printf("\n请保持手指与模块间的静止状态，以减少误差\r\n");
	
  while (1)
  {
		MAX30102_Task();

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
