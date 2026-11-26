#include "dwt/bsp_dwt.h"

void DWT_Init(void)
{
    /* 使能DWT外设 */
		//|=：按位或赋值，**只把第 24 位改成 1，其余所有位保持原样不变
    DEMCR |= (uint32_t)DEMCR_TRCENA;

    /* DWT CYCCNT寄存器计数清0 */
    DWT_CYCCNT = (uint32_t)0U;

    /* 使能Cortex-M DWT CYCCNT寄存器，开始计数 */
    DWT_CTRL |= (uint32_t)DWT_CTRL_CYCCNTENA;
}

/**
 * @brief 读取当前时间戳
 * @param 无
 * @retval 当前时间戳，即DWT_CYCCNT寄存器的值
 */
uint32_t DWT_GetTick(void)
{
    return ((uint32_t)DWT_CYCCNT);
}

/**
 * @brief 节拍数转化时间间隔(微秒单位)，算出1 个 tick 等于多少微秒
 * @param tick :需要转换的节拍数
 * @param frequency :内核时钟频率
 * @retval 时间间隔(微秒单位)
 */
uint32_t DWT_TickToMicrosecond(uint32_t tick,uint32_t frequency)
{
    return (uint32_t)(1000000.0/frequency*tick);
}

/**
 * @brief  DWT计数实现精确延时，32位计数器
 * @param  time :延迟长度，单位1 us
 * @retval 无
 * @note   无
 */
void DWT_DelayUs(uint32_t time)
{
    /* 将微秒转化为对应的时钟计数值，时钟周期/1s= */
    uint32_t tick_duration = time * (SystemCoreClock / 1000000);//整数除法，得到1 微秒有多少个时钟节拍  72000000 / 1000000 = 72
    uint32_t tick_start = DWT_GetTick();         /* 刚进入时的计数器值 */
    while(DWT_GetTick() - tick_start < tick_duration);
}

/**
 * @brief  DWT计数实现精确延时，32位计数器
 * @param  time :延迟长度，单位1 ms
 * @retval 无
 */
void DWT_DelayMs(uint32_t time)
{
    for(uint32_t i = 0; i < time; i++)
    {
        DWT_DelayUs(1000);
    }
}

/**
 * @brief  DWT计数实现精确延时，32位计数器
 * @param  time :延迟长度，单位1 s
 * @retval 无
 */
void DWT_DelayS(uint32_t time)
{
    for(uint32_t i = 0; i < time; i++)
    {
        DWT_DelayMs(1000);
    }
}
