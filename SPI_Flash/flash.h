#ifndef FLASH_H
// 头文件保护宏
#define FLASH_H


#include <stdint.h>
// 标准整数类型
#include "FreeRTOS.h"
// FreeRTOS 基础定义
#include "semphr.h"
// 信号量 API：SemaphoreHandle_t


//分区封装Flash_Part_Write→BufferWrite→PageWrite，分层调用。
// 分层调用关系：Flash_Part_Write -> SPI_FLASH_BufferWrite -> SPI_FLASH_PageWrite

// ===================== 1. W25Q64 分区定义（固定不变）=====================
// ===================== 1. W25Q64/EN25Q64 分区定义（8MB 空间）=====================
//设计优势：物理分区隔离，一个分区损坏不影响其他功能，符合工业设备设计规范。
/*前4M日志区 后4M补传缓存区*/
// 前 4MB 做日志区，后 4MB 做断网补传缓存区

#define LOG_PART_ADDR       0x000000U  
// 日志分区起始地址：0x000000（Flash 开头）
#define LOG_PART_SIZE       0x400000U								//日志
// 日志分区大小：4MB


#define CACHE_START_ADDR    (4 * 1024 * 1024)					//补传缓冲区
// 缓存分区起始地址：4MB
#define CACHE_END_ADDR      (8 * 1024 * 1024)
// 缓存分区结束地址：8MB
#define CACHE_SECTOR_SIZE   4096
// 扇区大小 4096 字节（擦除的最小单位）
#define CACHE_ENTRY_SIZE    128
// 每条缓存记录占 128 字节（见 flash.c 的 CacheEntry_t）

#define MAGIC_VALID         0xDEADBEEF
// 有效缓存记录的魔数：0xDEADBEEF
#define MAGIC_EMPTY         0xFFFFFFFF
// 空白 Flash 的默认值：0xFFFFFFFF

#define LOG_CONTENT_LEN     64U    // 单条日志内容最大长度
// 单条日志文本最大 64 字节
#define LOG_MAGIC           0x55AAU // 有效日志魔数
// 有效日志的魔数：0x55AA

// ===================== 2. 日志等级 & 日志结构体 =====================
typedef enum
// 日志等级枚举：
//   LOG_INFO=0  正常信息：联网、补传、启动
//   LOG_WARN=1  警告：断网、重连
//   LOG_ERROR=2 错误：Modbus 超时、SPI 故障
{
    LOG_INFO  = 0,   // 正常信息：联网、补传、启动
    LOG_WARN  = 1,   // 警告：断网、重连
    LOG_ERROR = 2    // 错误：Modbus超时、SPI故障
} Log_Level;






typedef struct
// 单条日志结构：76 字节（4+4+64+2 对齐后）
{
    uint32_t    time_stamp;    // 时间戳：系统运行滴答数 HAL_GetTick()
    // 时间戳：系统运行滴答数 HAL_GetTick()
    Log_Level   level;         // 日志等级
    // 日志等级
    uint8_t     content[LOG_CONTENT_LEN]; // 日志文本内容
    // 日志文本内容（最多 64 字节）
    uint16_t    magic;         // 魔数：判断这条日志是否有效
    // 魔数：判断这条日志是否有效
} Log_Obj;

#define LOG_OBJ_SIZE        sizeof(Log_Obj)					//76
// 一条日志占用的字节数（约 76 字节）

// ===================== 3. 全局互斥锁（Flash 全局保护）=====================
extern SemaphoreHandle_t flash_mutex;
// Flash 全局互斥锁（定义在 flash.c，main.c 创建）

// ===================== 4. 分区通用读写接口（新增）=====================
uint8_t Flash_Part_Read(uint32_t part_base, uint32_t offset, uint8_t *buf, uint16_t len);
// 分区读：从指定分区的偏移处读 len 字节
uint8_t Flash_Part_Write(uint32_t part_base, uint32_t offset, uint8_t *buf, uint16_t len);
// 分区写：往指定分区的偏移处写 len 字节

// ===================== 5. 日志接口（新增）=====================
void Log_Write(Log_Level level, const char *str);								//全工程通用日志写入入口
// 写一条日志（全工程通用日志入口）
uint8_t Log_ReadOne(uint32_t log_offset, Log_Obj *log_obj);			//单条日志读取，供 LVGL 界面使用。
// 按偏移读一条日志（供 LVGL 日志页显示）


extern volatile uint8_t g_mqtt_connected;
// MQTT 在线状态（定义在 Taskhandel.c）

void FlashCache_Init(void);
// 缓存分区初始化：扫描恢复断电续写位置
int FlashCache_Write(const char *json, uint16_t len);
// 写一条断网缓存
int FlashCache_Read(char *json, uint16_t capacity);
// 读一条待补传缓存
int FlashCache_MarkSent(void);
// 把当前缓存标记为已发送

#endif
