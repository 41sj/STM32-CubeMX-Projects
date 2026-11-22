#include "main.h"
#include "dwt/bsp_dwt.h"
#include "led/bsp_led.h"


void SystemClock_Config(void);

uint64_t begin=0;
uint64_t end=0;
uint64_t duration=0;
uint32_t task_us;


int main(void)
{

  HAL_Init();

  SystemClock_Config();
	
	DWT_Init();
	LED_GPIO_Config();

  while (1)
  {
		begin=DWT_GetTick();
		RGB_ALL_ON();//模拟任务开始
		DWT_DelayMs(1000);
		RGB_ALL_OFF();//模拟任务结束
		DWT_DelayMs(1000);
		
		end=DWT_GetTick();
		duration=end-begin;//计算耗时节拍数
		task_us=DWT_TickToMicrosecond(duration,SystemCoreClock);//将节拍数转换成微秒
		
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

