#ifndef APP_W25Q64
#define APP_W25Q64

#include "main.h"


#define TEST_SECTOR_ADDR    0x000000    // 扇区起始地址（4KB扇区）
#define TEST_DATA_SIZE      256         // 测试写入大小，1页大小

/************** 函数声明 **************/
void W25Q64_Task(void);

#endif /* APP_W25Q64 */
