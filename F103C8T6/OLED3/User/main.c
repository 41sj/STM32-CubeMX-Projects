#include "main.h"
#include "dwt/bsp_dwt.h"
#include "usart/bsp_usart.h"
#include "i2c/bsp_i2c.h" 
#include "oled/bsp_i2c_oled.h"
#include "fonts/bsp_fonts.h"



void SystemClock_Config(void);

uint64_t begin=0;
uint64_t end=0;
uint64_t duration=0;
uint32_t task_us;


int main(void)
{

  HAL_Init();

  SystemClock_Config();
	
	DWT_Init();//启动DWT计数器
	MX_USART1_UART_Init();//初始化串口
	MX_I2C1_Init();//初始化I2C
	OLED_Init();
	
	// 显示左半部分，起始位置为左上角 (0, 0)，大小为64×64像素
	OLED_DrawBitMap(0,0,64,64,coke_picture1);
	// 显示右半部分，起始位置为屏幕中部 (64, 0)，大小同样为64×64像素
	OLED_DrawBitMap(64,0,64,64,coke_picture2);
	
  while (1)
  {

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
