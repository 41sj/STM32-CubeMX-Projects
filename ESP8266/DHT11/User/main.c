#include "main.h"
#include "dwt/bsp_dwt.h"
#include "usart/bsp_usart.h"

#include "key/bsp_key.h"
#include "led/bsp_led.h"

#include "esp8266/app_esp8266.h"
#include "dht11/bsp_dht11.h"


void SystemClock_Config(void);



int main(void)
{

  HAL_Init();

  SystemClock_Config();
	
	DWT_Init();
	
  LED_GPIO_Config();
  KEY_GPIO_Init();

  DHT11_GPIO_Config();
  printf("DHT11初始化完成！ \r\n");

  Debug_UART_Init();//初始化调试串口，用于打印调试信息
  ESP8266_Task();//连接wifi并连接tcp服务器
  

  while (1)
  {
    ESP8266_SendSensorData_Task();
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
