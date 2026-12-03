#include "w25q64/bsp_spi_w25q64.h"
#include "spi/bsp_spi.h"

extern SPI_HandleTypeDef hspi1;

void FLASH_CS_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  // 开启GPIO外设时钟
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  // 初始拉高FLASH片选，W25Q64默认不选中
  HAL_GPIO_WritePin(FLASH_CS_GPIO_Port, FLASH_CS_Pin, GPIO_PIN_SET);

  // 配置FLASH_CS引脚：推挽输出
  GPIO_InitStruct.Pin = FLASH_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(FLASH_CS_GPIO_Port, &GPIO_InitStruct);
}
uint16_t SPI_FLASH_ReadDeviceID(void)
{
    uint8_t tx_buf[6] = {0};
    uint8_t rx_buf[6] = {0};
    uint16_t device_id = 0;

    tx_buf[0] =W25Q64_MANUFACTURER_DEVICE_ID; // 读取制造商设备ID命令
    tx_buf[1] = (uint8_t)((W25Q64_MANUFACTDEVICEID_ADDRESS >> 16) & 0xFF);  // 地址高字节
    tx_buf[2] = (uint8_t)((W25Q64_MANUFACTDEVICEID_ADDRESS >> 8) & 0xFF);   // 地址中字节
    tx_buf[3] = (uint8_t)((W25Q64_MANUFACTDEVICEID_ADDRESS & 0xFF));        // 地址低字节
    tx_buf[4] = W25Q64_DUMMY_BYTE; // 响应占位字节
    tx_buf[5] = W25Q64_DUMMY_BYTE; // 响应占位字节

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_TransmitReceive(&hspi1, tx_buf, rx_buf, sizeof(tx_buf), HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法读取设备ID \n");
        return 0; // 返回0表示读取失败
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    device_id = (rx_buf[4] << 8) | rx_buf[5]; // 组装设备ID
    return device_id; // 返回读取到的设备ID
}
uint32_t SPI_FLASH_ReadJEDECID(void)
{
    uint8_t tx_buf[4] = {W25Q64_JEDEC_ID, W25Q64_DUMMY_BYTE, W25Q64_DUMMY_BYTE, W25Q64_DUMMY_BYTE}; // JEDEC ID命令和占位字节
    uint8_t rx_buf[4] = {0};
    uint32_t jedec_id = 0;

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_TransmitReceive(&hspi1, tx_buf, rx_buf, sizeof(tx_buf), HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法读取JEDEC ID \n");
        return 0; // 返回0表示读取失败
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    jedec_id = (rx_buf[1] << 16) | (rx_buf[2] << 8) | rx_buf[3]; // 组装JEDEC ID
    return jedec_id; // 返回读取到的JEDEC ID
}
void SPI_FLASH_WriteEnable(void)
{
    uint8_t cmd = W25Q64_WRITE_ENABLE; // 写使能命令

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法发送写使能命令 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
}
void SPI_FLASH_WaitForWriteEnd(void)
{
    uint8_t cmd = W25Q64_READ_STATUS_REGISTER_1; // 读取状态寄存器1命令
    uint8_t status = 0;

    do
    {
        FLASH_CS_LOW();
        if (HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
        {
            printf("错误：发送读取状态寄存器命令失败！\r\n");
            FLASH_CS_HIGH();
            break;
        }
        if (HAL_SPI_Receive(&hspi1, &status, 1, HAL_MAX_DELAY) != HAL_OK)
        {
            printf("错误：接收状态寄存器失败！\r\n");
            FLASH_CS_HIGH();
            break;
        }
        FLASH_CS_HIGH();
    } while ((status & WIP_FLAG) == SET);
}
void SPI_FLASH_PowerDown(void)
{
    uint8_t cmd = W25Q64_POWER_DOWN; // 进入掉电模式命令

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法发送掉电命令 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
}
void SPI_FLASH_WakeUp(void)
{
    uint8_t cmd = W25Q64_RELEASE_POWER_DOWN_HPM_DEVICE_ID; // 释放掉电/高性能模式命令

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法发送唤醒命令  \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
}

void SPI_FLASH_BulkErase(void)
{
    SPI_FLASH_WriteEnable(); // 发送写使能命令,擦除和写入都要先传入写使能命令
    uint8_t cmd = W25Q64_CHIP_ERASE; // 全片擦除命令

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法发送全片擦除命令 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    SPI_FLASH_WaitForWriteEnd(); // 等待擦除完成
}

void SPI_FLASH_SectorErase(uint32_t sectorAddress)
{
    SPI_FLASH_WriteEnable(); // 发送写使能命令,擦除和写入都要先传入写使能命令
    uint8_t tx_buf[4] = {W25Q64_SECTOR_ERASE_4KB, 0, 0, 0}; // 扇区擦除命令和地址占位字节

    // 将扇区地址拆分为3个字节
    tx_buf[1] = (uint8_t)((sectorAddress >> 16) & 0xFF); // 地址高字节
    tx_buf[2] = (uint8_t)((sectorAddress >> 8) & 0xFF);  // 地址中字节
    tx_buf[3] = (uint8_t)(sectorAddress & 0xFF);         // 地址低字节

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, tx_buf, sizeof(tx_buf), HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，无法发送扇区擦除命令 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    SPI_FLASH_WaitForWriteEnd(); // 等待擦除完成
}

void SPI_FLASH_WritePage(uint32_t write_address, uint8_t *buffer, uint16_t length)
{
  //跨页不允许写入
    if (length+(write_address % W25Q64_SPI_FLASH_PAGESIZE) > W25Q64_SPI_FLASH_PAGESIZE)
    {
        printf("写入长度超过页大小限制 \n");
        return; // 超过页大小，直接返回
    }

    SPI_FLASH_WriteEnable(); // 发送写使能命令

    uint8_t tx_buf[4] = {0}; // 命令+地址
    tx_buf[0] = W25Q64_PAGE_PROGRAM; // 页面编程命令
    tx_buf[1] = (uint8_t)((write_address >> 16) & 0xFF); // 地址高字节
    tx_buf[2] = (uint8_t)((write_address >> 8) & 0xFF);  // 地址中字节
    tx_buf[3] = (uint8_t)(write_address & 0xFF);         // 地址低字节


    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, tx_buf, 4 , HAL_MAX_DELAY) != HAL_OK)//发送写入的命令和地址
    {
        FLASH_CS_HIGH();
        printf("SPI传输错误，发送页写入命令失败 \n");
        return;
    }
    // 紧接着发送数据，不要提前拉高CS！
    if(HAL_SPI_Transmit(&hspi1, buffer, length, HAL_MAX_DELAY) != HAL_OK)//发送写入内容
    {
        FLASH_CS_HIGH();
        printf("SPI传输错误，发送写入数据失败 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
    SPI_FLASH_WaitForWriteEnd(); // 等待写入完成
}
void SPI_FLASH_WriteBuffer(uint32_t write_addr, uint8_t* buffer, uint32_t size)
{
    uint32_t write_num = size;                  // 剩余写入字节数
    uint32_t current_addr = write_addr;         // 当前写入地址
    uint32_t offset = write_addr % W25Q64_SPI_FLASH_PAGESIZE;  // 当前地址在页内的偏移量

    // 如果起始地址不是页起始地址，先写入页剩余空间的数据
    if(offset != 0) {
        uint32_t page_remain = W25Q64_SPI_FLASH_PAGESIZE - offset; // 当前页剩余空间
        if(write_num > page_remain) {
            SPI_FLASH_WritePage(current_addr, buffer, page_remain); // 写满当前页剩余空间
            current_addr += page_remain;        // 地址后移
            buffer += page_remain;              // 数据指针后移
            write_num -= page_remain;           // 剩余数据减少
        } else {
            SPI_FLASH_WritePage(current_addr, buffer, write_num); // 数据不足一页，直接写入
            return;
        }
    }

    // 按整页写入剩余数据
    while(write_num > 0) {
        uint16_t write_size = (write_num > W25Q64_SPI_FLASH_PAGESIZE) ? W25Q64_SPI_FLASH_PAGESIZE : write_num;
        SPI_FLASH_WritePage(current_addr, buffer, write_size); // 写入一页数据
        current_addr += write_size;             // 地址后移
        buffer += write_size;                   // 数据指针后移
        write_num -= write_size;                // 剩余数据减少
    }
}

void SPI_FLASH_ReadBuffer(uint32_t read_addr,uint8_t*buffer,uint32_t size)
{
    uint8_t tx_buf[4] = {0}; // 命令+地址缓冲区
    tx_buf[0] = W25Q64_READ_DATA; // 读取数据命令
    tx_buf[1] = (uint8_t)((read_addr >> 16) & 0xFF); // 地址高字节
    tx_buf[2] = (uint8_t)((read_addr >> 8) & 0xFF);  // 地址中字节
    tx_buf[3] = (uint8_t)(read_addr & 0xFF);         // 地址低字节

    FLASH_CS_LOW(); // 拉低片选，选中Flash
    if(HAL_SPI_Transmit(&hspi1, tx_buf, sizeof(tx_buf), HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理传输错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，发送读取命令失败 \n");
        return;
    }
    if(HAL_SPI_Receive(&hspi1, buffer, size, HAL_MAX_DELAY) != HAL_OK)
    {
        // 处理接收错误
        FLASH_CS_HIGH(); // 拉高片选，释放Flash
        printf("SPI传输错误，接收数据失败 \n");
        return;
    }
    FLASH_CS_HIGH(); // 拉高片选，释放Flash
}