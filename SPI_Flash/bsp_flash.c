#include "stm32f4xx.h"
// STM32F4 寄存器定义
#include "bsp_flash.h"
// 本文件头文件：W25Q 指令宏、片选宏、SPI_FLASH_* 函数声明
#include "spi.h"
// SPI 头文件：hspi2 句柄（Flash 挂在 SPI2 上）

static __IO uint32_t  SPITimeout = SPIT_LONG_TIMEOUT;   
// SPI 等待超时计数器：每等一次标志位递减，减到 0 判超时
static uint16_t SPI_TIMEOUT_UserCallback(uint8_t errorCode);
// 超时回调函数声明（私有）




void SPI_FLASH_Init(void)
// Flash 底层初始化：把片选脚 PB12 配成输出并拉高，然后使能 SPI2
{
    // 1. 初始化 CS 引脚（PB12）
    __HAL_RCC_GPIOB_CLK_ENABLE();          // 确保 GPIOB 时钟开启
    // 确保 GPIOB 时钟打开（片选在 PB12）
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    // GPIO 初始化结构体
    GPIO_InitStruct.Pin = FLASH_CS_PIN;    // PB12
    // 片选脚 PB12
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    // 推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    // 无上下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    // 低速档
    HAL_GPIO_Init(FLASH_CS_GPIO_PORT, &GPIO_InitStruct);
    // 把 PB12 配置写入 GPIOB
    HAL_GPIO_WritePin(FLASH_CS_GPIO_PORT, FLASH_CS_PIN, GPIO_PIN_SET); // CS 拉高
    // 片选默认拉高：Flash 不选中（不选中时 MISO 高阻，避免干扰总线）

    // 2. 使能 SPI2 外设（关键！）
    __HAL_SPI_ENABLE(&hspi2);
    // 使能 SPI2 外设：CubeMX 的 HAL_SPI_Init 不会自动置 SPE 位，这里手动打开（关键）
}

/*4KB 扇区擦除*/
void SPI_FLASH_SectorErase(uint32_t SectorAddr)
// 4KB 扇区擦除：SectorAddr 是 24 位字节地址，任意地址所在扇区都会被擦成 0xFF
{
  SPI_FLASH_WriteEnable();
  // 先发写使能 0x06：Flash 规定擦/写之前必须置 WEL 位
  SPI_FLASH_WaitForWriteEnd();
  // 等上一次操作结束（WIP 位为 0）

  SPI_FLASH_CS_LOW();
  // 片选拉低，选中 Flash
  SPI_FLASH_SendByte(W25X_SectorErase);
  // 发扇区擦除指令 0x20
  SPI_FLASH_SendByte((SectorAddr & 0xFF0000) >> 16);
  // 发地址高 8 位（bit23~16）
  SPI_FLASH_SendByte((SectorAddr & 0xFF00) >> 8);
  // 发地址中 8 位（bit15~8）
  SPI_FLASH_SendByte(SectorAddr & 0xFF);
  // 发地址低 8 位（bit7~0）
  SPI_FLASH_CS_HIGH();
  // 片选拉高，触发擦除

  SPI_FLASH_WaitForWriteEnd();
  // 等擦除完成：扇区擦除典型 45ms，最长 400ms，内部会轮询 WIP 位
}

void SPI_FLASH_BulkErase(void)
// 整片擦除：把整个 8MB 全部擦成 0xFF（耗时很长，本工程运行时不调用）
{
  SPI_FLASH_WriteEnable();
  // 写使能

  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_ChipErase);
  // 发整片擦除指令 0xC7
  SPI_FLASH_CS_HIGH();
  // 片选拉高，开始擦除

  SPI_FLASH_WaitForWriteEnd();
  // 等擦除结束（整片擦除可能几十秒，注意 SPI_FLASH_WaitForWriteEnd 里有 1s 超时保护）
}

//单页写入（一页 256 字节）
void SPI_FLASH_PageWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
// 单页写入：一页 256 字节，写地址和长度都不能跨页（跨页由 BufferWrite 拆分）
{
  SPI_FLASH_WriteEnable();			//发送写使能指令 0x06
  // 写使能 0x06

  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_PageProgram);
  // 发页编程指令 0x02
  SPI_FLASH_SendByte((WriteAddr & 0xFF0000) >> 16);		//W25Q 是 24 位地址，分 3 字节依次发送：
  // 发地址高 8 位（W25Q 是 24 位地址，分 3 字节发送）
  SPI_FLASH_SendByte((WriteAddr & 0xFF00) >> 8);
  // 发地址中 8 位
  SPI_FLASH_SendByte(WriteAddr & 0xFF);
  // 发地址低 8 位

  if(NumByteToWrite > SPI_FLASH_PerWritePageSize)
  // 一次写的字节数超过一页（256）
  {
     NumByteToWrite = SPI_FLASH_PerWritePageSize;
     // 截断到一页大小
     FLASH_ERROR("SPI_FLASH_PageWrite too large!");
     // 打印错误提示：超出部分被丢掉
  }

  while (NumByteToWrite--)
  // 逐个字节发送数据
  {
    SPI_FLASH_SendByte(*pBuffer);
    // 发一个字节
    pBuffer++;
    // 指针后移
  }

  SPI_FLASH_CS_HIGH();
  // 片选拉高：真正开始内部编程
  SPI_FLASH_WaitForWriteEnd();
  // 等编程完成（典型 0.7ms，最长 3ms）
}

/*自动分页批量写入（上层最常用）
	pBuffer待写入数据
	WriteAddr：待写入的 Flash 绝对起始地址
	NumByteToWrite：本次总共要写入的字节数长度*/
void SPI_FLASH_BufferWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
// 批量写入：自动按 256 字节页边界拆分，上层可以写任意长度、任意起始地址
{
  while (NumByteToWrite != 0U)
  // 还有数据没写完就继续
  {
    uint16_t page_space = SPI_FLASH_PageSize - WriteAddr % SPI_FLASH_PageSize;
    // 当前页还剩多少字节可写 = 256 - (地址 % 256)
    uint16_t chunk = NumByteToWrite < page_space ? NumByteToWrite : page_space;
    // 本次写多少 = 剩余数据量和页剩余空间取较小者
    SPI_FLASH_PageWrite(pBuffer, WriteAddr, chunk);
    // 写一页
    pBuffer += chunk;
    // 数据指针前移
    WriteAddr += chunk;
    // 地址前移
    NumByteToWrite -= chunk;
    // 剩余字节数减少
  }
}

/*批量读取（上层最常用）*/
/*
写：受 256 字节页限制，必须分页拆分 → BufferWrite 拆分调用 PageWrite；
读：无任何分页限制，一次发地址连续读完 → BufferRead 单层实现，不需要拆分。
*/
void SPI_FLASH_BufferRead(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead)
// 批量读取：从 ReadAddr 开始连续读 NumByteToRead 个字节（读没有页限制，一次读完）
{
  // 1. 片选拉低，选中Flash
  SPI_FLASH_CS_LOW();
  // 片选拉低，选中 Flash

  // 2. 发送读指令 + 24位物理地址
  SPI_FLASH_SendByte(W25X_ReadData);        // 读指令 0x03
  // 发读数据指令 0x03
  SPI_FLASH_SendByte((ReadAddr & 0xFF0000) >> 16); // 地址高8位
  // 地址高 8 位
  SPI_FLASH_SendByte((ReadAddr& 0xFF00) >> 8);     // 地址中8位
  // 地址中 8 位
  SPI_FLASH_SendByte(ReadAddr & 0xFF);             // 地址低8位
  // 地址低 8 位

  // 3. 循环读取指定字节数
  while (NumByteToRead--)
  // 循环读指定字节数
  {
    // 发送哑字节 0xFF，同时接收Flash返回的数据
    *pBuffer = SPI_FLASH_SendByte(Dummy_Byte);
    // 发哑字节 0xFF 换回一个字节数据
     pBuffer++;
     // 指针后移
  }

  // 4. 片选拉高，释放Flash
  SPI_FLASH_CS_HIGH();
  // 片选拉高，释放 Flash
}

uint32_t SPI_FLASH_ReadID(void)
// 读 JEDEC ID（指令 0x9F）：返回 3 字节，格式 厂商ID + 存储类型 + 容量
{
  uint32_t Temp = 0, Temp0 = 0, Temp1 = 0, Temp2 = 0;
  // Temp0/1/2 分别存三字节，Temp 存拼好的 24 位 ID

  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_JedecDeviceID);
  // 发 0x9F（JEDEC ID 指令）

  Temp0 = SPI_FLASH_SendByte(Dummy_Byte);
  // 读厂商 ID（Winbond=0xEF，EON=0x1C）
  Temp1 = SPI_FLASH_SendByte(Dummy_Byte);
  // 读存储类型
  Temp2 = SPI_FLASH_SendByte(Dummy_Byte);
  // 读容量代码（0x17 表示 64Mbit=8MB）

  SPI_FLASH_CS_HIGH();
  // 片选拉高
  Temp = (Temp0 << 16) | (Temp1 << 8) | Temp2;
  // 拼成 24 位 ID 返回：EN25Q64 应为 0x1C3017，W25Q64 应为 0xEF4017
  return Temp;
}

uint32_t SPI_FLASH_ReadDeviceID(void)
// 读设备 ID（旧指令 0xAB）：返回 1 字节
{
  uint32_t Temp = 0;
  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_DeviceID);
  // 发 0xAB
  SPI_FLASH_SendByte(Dummy_Byte);
  // 发 3 个哑字节跳过前 3 个字节
  SPI_FLASH_SendByte(Dummy_Byte);
  SPI_FLASH_SendByte(Dummy_Byte);
  Temp = SPI_FLASH_SendByte(Dummy_Byte);
  // 第 4 个字节是设备 ID
  SPI_FLASH_CS_HIGH();
  // 片选拉高
  return Temp;
  // 返回设备 ID
}

void SPI_FLASH_StartReadSequence(uint32_t ReadAddr)
// 启动连续读序列：发指令+地址后不拉高片选，之后可以用 ReadByte 连续读
{
  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_ReadData);
  // 读指令 0x03
  SPI_FLASH_SendByte((ReadAddr & 0xFF0000) >> 16);
  // 地址高 8 位
  SPI_FLASH_SendByte((ReadAddr& 0xFF00) >> 8);
  // 地址中 8 位
  SPI_FLASH_SendByte(ReadAddr & 0xFF);
  // 地址低 8 位
}

uint8_t SPI_FLASH_ReadByte(void)
// 在 StartReadSequence 之后连续读 1 个字节
{
  return SPI_FLASH_SendByte(Dummy_Byte);
  // 发哑字节换回数据
}

uint8_t SPI_FLASH_SendByte(uint8_t byte)
// SPI2 收发一个字节：等发送缓冲空 -> 写数据 -> 等接收缓冲非空 -> 读回数据
{
  SPITimeout = SPIT_FLAG_TIMEOUT;
  // 重置超时计数
  while (__HAL_SPI_GET_FLAG(&SpiHandle, SPI_FLAG_TXE) == RESET)
  // 等 TXE（发送缓冲空）标志：空了才能写下一个字节
  {
    if((SPITimeout--) == 0) return SPI_TIMEOUT_UserCallback(0);
    // 超时：回调打印错误并返回 0
  }

  WRITE_REG(SpiHandle.Instance->DR, byte);
  // 把要发的字节写进 SPI2 数据寄存器，硬件开始移位发送
  SPITimeout = SPIT_FLAG_TIMEOUT;
  // 重置超时计数

  while (__HAL_SPI_GET_FLAG(&SpiHandle, SPI_FLAG_RXNE) == RESET)
  // 等 RXNE（接收缓冲非空）标志：说明一个字节收发完成
  {
    if((SPITimeout--) == 0) return SPI_TIMEOUT_UserCallback(1);
    // 超时：回调打印错误并返回 0
  }

  return READ_REG(SpiHandle.Instance->DR);
  // 读出接收到的字节并返回（全双工，发的同时收）
}

uint16_t SPI_FLASH_SendHalfWord(uint16_t HalfWord)
// SPI2 收发半个字（16 位）：流程和 SendByte 一样，只是数据宽度不同（本工程 8 位模式，未用）
{
  SPITimeout = SPIT_FLAG_TIMEOUT;
  while (__HAL_SPI_GET_FLAG(&SpiHandle, SPI_FLAG_TXE) == RESET)
  {
    if((SPITimeout--) == 0) return SPI_TIMEOUT_UserCallback(2);
  }

  WRITE_REG(SpiHandle.Instance->DR, HalfWord);
  // 写 16 位数据到 DR
  SPITimeout = SPIT_FLAG_TIMEOUT;

  while (__HAL_SPI_GET_FLAG(&SpiHandle, SPI_FLAG_RXNE) == RESET)
  {
    if((SPITimeout--) == 0) return SPI_TIMEOUT_UserCallback(3);
  }

  return READ_REG(SpiHandle.Instance->DR);
}

void SPI_FLASH_WriteEnable(void)
// 写使能：发 0x06 指令，把 Flash 的 WEL 位置 1
{
  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_WriteEnable);
  // 发 0x06
  SPI_FLASH_CS_HIGH();
  // 片选拉高
}

void SPI_FLASH_WaitForWriteEnd(void)
// 等待写操作结束：循环读状态寄存器，直到 WIP（忙）位为 0
{
  uint8_t FLASH_Status = 0;
  // 状态寄存器值

  SPI_FLASH_CS_LOW();
  // 片选拉低
  SPI_FLASH_SendByte(W25X_ReadStatusReg);
  // 发读状态寄存器指令 0x05

  uint32_t start = HAL_GetTick();
  // 记录开始时刻：总超时 1000ms
  do
  {
    FLASH_Status = SPI_FLASH_SendByte(Dummy_Byte);
    // 读状态寄存器
    if ((FLASH_Status & WIP_Flag) == 0U)
    // WIP 位为 0：不忙了，跳出循环
      break;
    if (HAL_GetTick() - start >= 1000U)
    // 超过 1s 还在忙：判超时
    {
      SPI_FLASH_CS_HIGH();
      // 片选拉高
      SPI_TIMEOUT_UserCallback(4);
      // 回调打印超时错误
      return;
    }
  } while (1);

  SPI_FLASH_CS_HIGH();
  // 片选拉高，结束
}

void SPI_Flash_PowerDown(void)   
// 进入掉电模式：Flash 低功耗待机（本工程未调用）
{ 
  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_PowerDown);
  SPI_FLASH_CS_HIGH();
}   

void SPI_Flash_WAKEUP(void)   
// 唤醒：退出掉电模式（本工程未调用）
{
  SPI_FLASH_CS_LOW();
  SPI_FLASH_SendByte(W25X_ReleasePowerDown);
  SPI_FLASH_CS_HIGH();
}   

static uint16_t SPI_TIMEOUT_UserCallback(uint8_t errorCode)
// SPI 超时回调：打印错误码并返回 0
{
  FLASH_ERROR("SPI 等待超时!errorCode = %d",errorCode);
  // 用 printf 打印超时错误码（调试用）
  return 0;
}
