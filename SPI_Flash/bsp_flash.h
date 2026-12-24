#ifndef __SPI_FLASH_H
// 头文件保护宏
#define __SPI_FLASH_H

#include "stm32f4xx_hal.h"
// HAL 头文件：SPI/GPIO 类型与函数
#include <stdio.h>
// 标准输入输出：printf（调试宏用）
//#include "spi.h"

#define  sFLASH_ID                        0XEF4017     // W25Q64
// W25Q64 的 JEDEC ID：0xEF4017（板载 EN25Q64 实际是 0x1C3017，读 ID 校验时注意）
#define SPI_FLASH_PageSize              256
// 页大小 256 字节：W25Q/EN25Q 一页固定 256 字节
#define SPI_FLASH_PerWritePageSize      256
// 单次页编程最大 256 字节

/* 命令定义 */
#define W25X_WriteEnable        0x06 
// 写使能：擦/写之前必须先发
#define W25X_WriteDisable        0x04 
// 写禁止
#define W25X_ReadStatusReg        0x05 
// 读状态寄存器 1
#define W25X_WriteStatusReg        0x01 
// 写状态寄存器
#define W25X_ReadData            0x03 
// 读数据（普通读）
#define W25X_FastReadData        0x0B 
// 快速读（带 8 个 dummy 时钟）
#define W25X_FastReadDual        0x3B 
// 双线快速读
#define W25X_PageProgram        0x02 
// 页编程（写）
#define W25X_BlockErase            0xD8 
// 块擦除（64KB）
#define W25X_SectorErase        0x20 
// 扇区擦除（4KB）
#define W25X_ChipErase            0xC7 
// 整片擦除
#define W25X_PowerDown            0xB9 
// 掉电
#define W25X_ReleasePowerDown   0xAB 
// 释放掉电/唤醒
#define W25X_DeviceID           0xAB 
// 读设备 ID（旧指令）
#define W25X_ManufactDeviceID   0x90 
// 读制造商/设备 ID
#define W25X_JedecDeviceID      0x9F
// 读 JEDEC ID（3 字节）

#define WIP_Flag                0x01
// 状态寄存器 WIP 位：1=正在擦写忙，0=空闲
#define Dummy_Byte              0xFF
// 哑字节：SPI 读数据时主机要发 0xFF 才能换回从机数据

/* ====================== 修正：对接 CubeMX SPI2 ====================== */
#define SPIx                             SPI2
// 本工程 Flash 挂在 SPI2 上

// 🔥 核心修复：直接用 CubeMX 生成的 hspi2
//extern SPI_HandleTypeDef hspi2;
#define SpiHandle                         hspi2
// SPI 句柄用 CubeMX 生成的 hspi2

/* 引脚定义 —— 全部使用你 CubeMX 的配置 */
#define FLASH_CS_PIN                     GPIO_PIN_12          // PB12
// Flash 片选引脚：PB12
#define FLASH_CS_GPIO_PORT               GPIOB
// Flash 片选端口：GPIOB

/* CS 控制（使用 HAL 标准函数）*/
#define SPI_FLASH_CS_LOW()       HAL_GPIO_WritePin(FLASH_CS_GPIO_PORT, FLASH_CS_PIN, GPIO_PIN_RESET)
// 片选拉低：选中 Flash
#define SPI_FLASH_CS_HIGH()      HAL_GPIO_WritePin(FLASH_CS_GPIO_PORT, FLASH_CS_PIN, GPIO_PIN_SET)
// 片选拉高：取消选中

/* 超时 */
#define SPIT_FLAG_TIMEOUT         ((uint32_t)0x1000)
// 等标志位的超时计数初值 0x1000（约 4096 次轮询）
#define SPIT_LONG_TIMEOUT         ((uint32_t)(10 * SPIT_FLAG_TIMEOUT))
// 长超时：10 倍，用于预留

/* 调试输出 */
#define FLASH_DEBUG_ON         1
// 调试开关：1 打开 FLASH_DEBUG 打印，0 关闭
// （第 56 行起的 FLASH_DEBUG 宏是带行号的多行宏，受这个开关控制）
#define FLASH_INFO(fmt,arg...)           printf("<<-FLASH-INFO->> "fmt"\n",##arg)
// INFO 级别打印宏
#define FLASH_ERROR(fmt,arg...)          printf("<<-FLASH-ERROR->> "fmt"\n",##arg)
// ERROR 级别打印宏
#define FLASH_DEBUG(fmt,arg...)          do{\
                                          if(FLASH_DEBUG_ON)\
                                          printf("<<-FLASH-DEBUG->> [%d]"fmt"\n",__LINE__, ##arg);\
                                          }while(0)

/* 函数声明 */
void SPI_FLASH_Init(void);
// 初始化：片选脚配置 + 使能 SPI2
void SPI_FLASH_SectorErase(uint32_t SectorAddr);
// 擦除一个 4KB 扇区
void SPI_FLASH_BulkErase(void);
// 整片擦除
void SPI_FLASH_PageWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
// 写一页（不超过 256 字节）
void SPI_FLASH_BufferWrite(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite);
// 批量写：自动分页
void SPI_FLASH_BufferRead(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead);
// 批量读：连续读
uint32_t SPI_FLASH_ReadID(void);
// 读 JEDEC ID（3 字节）
uint32_t SPI_FL_ReadDeviceID(void);
// 读设备 ID（旧指令）
void SPI_FLASH_StartReadSequence(uint32_t ReadAddr);
// 启动连续读序列
void SPI_Flash_PowerDown(void);
// 进入掉电模式
void SPI_Flash_WAKEUP(void);
// 唤醒
uint8_t SPI_FLASH_ReadByte(void);
// 连续读模式下读一个字节
uint8_t SPI_FLASH_SendByte(uint8_t byte);
// SPI2 收发一个字节
uint16_t SPI_FLASH_SendHalfWord(uint16_t HalfWord);
// SPI2 收发半个字
void SPI_FLASH_WriteEnable(void);
// 写使能
void SPI_FLASH_WaitForWriteEnd(void);
// 等待写操作结束

#endif
