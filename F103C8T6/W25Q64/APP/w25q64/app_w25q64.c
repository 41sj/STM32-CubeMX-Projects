#include "w25q64/app_w25q64.h"
#include "w25q64/bsp_spi_w25q64.h"
#include "spi/bsp_spi.h"


static uint8_t tx_buffer[TEST_DATA_SIZE];
static uint8_t rx_buffer[TEST_DATA_SIZE];

void W25Q64_Task(void)
{
    MX_SPI1_Init(); // 初始化SPI接口
    FLASH_CS_GPIO_Init(); // 初始化Flash片选引脚

    uint32_t jedc_id =SPI_FLASH_ReadJEDECID();
    printf("JEDEC ID: 0x%06X\n", jedc_id);
    if(jedc_id != WFLASH_ID)
    {
        printf("JEDEC ID不匹配，Flash初始化失败 \n");
        return;
    }
    else
    {
        printf("JEDEC ID匹配，Flash初始化成功 \n");
    }
    uint32_t device_id = SPI_FLASH_ReadDeviceID();
    printf("厂商 Device ID: 0x%04X\n", device_id);

    //擦除一个扇区（准备写入）
    SPI_FLASH_SectorErase(TEST_SECTOR_ADDR);
    for (uint16_t i = 0; i < TEST_DATA_SIZE; i++)
    // 准备测试数据：填入 0~255
    for (uint16_t i = 0; i < TEST_DATA_SIZE; i++)
    {
        tx_buffer[i] = (uint8_t)(i & 0xFF);      // 生成测试数据
    }

    // 打印写入的数据
    printf("写入数据: \r\n");
    for (uint16_t i = 0; i < TEST_DATA_SIZE; i++)
    {
        printf("%02X ", tx_buffer[i]);          // 打印数据
        if ((i + 1) % 32 == 0) printf(" \r\n");
    }

    // 写入数据（跨页写入）
    SPI_FLASH_WriteEnable();                     // 写使能
    SPI_FLASH_WriteBuffer(TEST_SECTOR_ADDR, tx_buffer, TEST_DATA_SIZE);  // 写数据

    // 读取写入的数据到缓存
    SPI_FLASH_ReadBuffer(TEST_SECTOR_ADDR, rx_buffer, TEST_DATA_SIZE);   // 读数据

    // 打印读取的数据
    printf("读取数据:  \r\n");
    for (uint16_t i = 0; i < TEST_DATA_SIZE; i++)
    {
        printf("%02X ", rx_buffer[i]);          // 打印读取结果
        if ((i + 1) % 32 == 0) printf("\r\n");
    }
    // 校验写入与读取数据是否一致
    if (memcmp(tx_buffer, rx_buffer, TEST_DATA_SIZE) != 0)  // 数据比较
    {
        printf("W25Q64 数据校验失败! \r\n");    // 校验失败提示
        return;
    }
    printf("W25Q64 读写测试成功!\r\n");        // 成功提示

    // 进入掉电模式并延时后唤醒
    SPI_FLASH_PowerDown();                    // 掉电模式
    HAL_Delay(10);                            // 等待一段时间
    SPI_FLASH_WakeUp();                       // 唤醒设备

    // 再次读取 JEDEC ID 确认设备是否仍在线
    jedc_id = SPI_FLASH_ReadJEDECID();
    if (jedc_id != WFLASH_ID)
    {
        printf("JEDEC_ID校验失败，ID=0x%X \r\n", jedc_id);
        return;
    }
    printf("JEDEC_ID校验通过，ID=0x%X \r\n", jedc_id);  // 最终验证

}