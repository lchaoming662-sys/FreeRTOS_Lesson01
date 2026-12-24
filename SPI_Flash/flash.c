#include "flash.h"
// 本文件头文件：分区地址宏、Log_Obj 结构、Cache 接口声明
#include "bsp_flash.h"
// Flash 底层驱动：读 ID、擦除、读写
#include "iwdg.h"
// 看门狗句柄：扫描大分区时中途喂狗，防止 20s 溢出复位
#include <stddef.h>
// 标准定义：NULL、size_t
#include <string.h>
// 字符串函数：memcpy / memset / memcmp / strncpy

#define MAGIC_SENT 0U
// 已发送标记：把缓存记录开头的 magic 改写成 0，表示这条已补传

typedef struct {
    // 缓存记录格式（固定 128 字节）：magic + 时间戳 + 数据长度 + 数据（116 字节）
    uint32_t magic;
    // 魔数：0xDEADBEEF 表示这条记录有效，0xFFFFFFFF 表示空白，0 表示已发送
    uint32_t timestamp;
    // 记录写入时的系统 tick，方便排查补传顺序
    uint16_t data_len;
    // 本条 JSON 实际长度
    uint8_t data[CACHE_ENTRY_SIZE - 12];
    // JSON 内容，最多 128-12 = 116 字节
} CacheEntry_t;

_Static_assert(sizeof(CacheEntry_t) == CACHE_ENTRY_SIZE, "Cache format size changed");
// 编译期断言：结构体大小必须正好 128 字节，防止以后改字段导致 Flash 格式错位
SemaphoreHandle_t flash_mutex;
// Flash 全局互斥锁：定义在这里，main.c 里 extern 并创建
volatile uint32_t log_write_offset;
// 日志区当前写到的偏移：掉电重启后由 FlashCache_Init 扫描恢复
static uint32_t write_addr = CACHE_START_ADDR;
// 缓存区下一个可写地址：初始指向缓存分区起始（4MB）
static uint32_t read_addr = CACHE_START_ADDR;
// 缓存区下一条待读地址：初始指向缓存分区起始
static uint8_t initialized;
// 初始化完成标志：为 0 时所有读写接口直接拒绝，防止误操作 Flash

static int partition_contains(uint32_t base, uint32_t offset, uint16_t length)
// 私有函数：判断 offset~offset+length 是否落在 base 指定的分区内，防止越界写到别的区
{
    uint32_t size;
    if (base == LOG_PART_ADDR)
    // base 是日志分区：上界就是缓存分区起点
        size = CACHE_START_ADDR;
    else if (base == CACHE_START_ADDR)
    // base 是缓存分区：上界是缓存分区终点
        size = CACHE_END_ADDR - CACHE_START_ADDR;
    else
    // 其他 base：非法分区，返回 0
        return 0;
    return offset <= size && length <= size - offset;
    // 偏移和长度都不越界才返回 1
}

uint8_t Flash_Part_Read(uint32_t base, uint32_t offset, uint8_t *buf, uint16_t len)
// 分区读：从 base+offset 读 len 字节到 buf，成功返回 0，失败返回 1
{
    if (!initialized || !buf || !partition_contains(base, offset, len))
    // 未初始化 / buf 为空 / 越界：直接失败
        return 1;
    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁：SPI2 总线同一时刻只能一个任务用
    SPI_FLASH_BufferRead(buf, base + offset, len);
    // 调底层批量读
    xSemaphoreGive(flash_mutex);
    // 释放互斥锁
    return 0;
    // 返回 0 成功
}

uint8_t Flash_Part_Write(uint32_t base, uint32_t offset, uint8_t *buf, uint16_t len)
// 分区写：把 buf 的 len 字节写到 base+offset，成功返回 0，失败返回 1
{
    if (!initialized || !buf || !partition_contains(base, offset, len))
    // 未初始化 / buf 为空 / 越界：直接失败
        return 1;
    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁
    SPI_FLASH_BufferWrite(buf, base + offset, len);
    // 调底层批量写（内部自动分页）
    xSemaphoreGive(flash_mutex);
    // 释放互斥锁
    return 0;
    // 返回 0 成功
}

static int is_erased(const void *buffer, size_t size)
// 私有函数：判断一块缓冲区是不是全 0xFF（Flash 擦除后的空白状态）
{
    const uint8_t *bytes = buffer;
    // 按字节访问
    for (size_t i = 0; i < size; ++i)
    // 逐字节检查
        if (bytes[i] != 0xFF)
        // 出现一个不是 0xFF 的字节：不是空白
            return 0;
    return 1;
    // 全是 0xFF：是空白，返回 1
}

void Log_Write(Log_Level level, const char *text)
// 写一条日志到日志分区：level=等级，text=文本内容
{
    if (!initialized || !text)
    // 未初始化或 text 为空：直接返回
        return;

    Log_Obj entry = {0};
    // 组装一条日志对象，先清零
    entry.time_stamp = HAL_GetTick();
    // 记录当前系统 tick 作为时间戳
    entry.level = level;
    // 记录日志等级
    entry.magic = LOG_MAGIC;
    // 写魔数 0x55AA：标记这条日志有效
    strncpy((char *)entry.content, text, sizeof(entry.content) - 1U);
    // 拷贝日志文本，最多 63 字节并保证结尾有 '\0'

    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁
    if (log_write_offset + sizeof(entry) <= CACHE_START_ADDR) {
        // 日志区还没写满（写到 4MB 之前）
        SPI_FLASH_BufferWrite((uint8_t *)&entry, log_write_offset, sizeof(entry));
        // 把这条日志追加写到日志区
        log_write_offset += sizeof(entry);
        // 写指针后移一条日志的大小（76 字节）
    }
    xSemaphoreGive(flash_mutex);
    // 释放互斥锁
}

uint8_t Log_ReadOne(uint32_t offset, Log_Obj *entry)
// 按偏移读一条日志：成功返回 0，失败（魔数不对）返回 1
{
    if (Flash_Part_Read(LOG_PART_ADDR, offset, (uint8_t *)entry, sizeof(*entry)) ||
        entry->magic != LOG_MAGIC)
        return 1;
        // 从日志分区读一个 Log_Obj，魔数不对（空白/未写过）就返回 1
    entry->content[sizeof(entry->content) - 1U] = '\0';
    // 强制给 content 补结束符，防止读出未初始化内存
    return 0;
    // 返回 0 成功
}

void FlashCache_Init(void)
// 缓存分区初始化：上电时扫描 Flash，恢复日志写指针和缓存写/读指针，实现断电续写
{
    uint32_t id = SPI_FLASH_ReadID();
    // 读 Flash JEDEC ID
    if (id == 0xFFFFFFU || (id & 0xFFU) != 0x17U)
    // ID 全 0xFF（没焊/没连上）或容量代码不是 0x17（不是 64Mbit=8MB）：不初始化，直接返回
        return;

    /* Recover the append position without erasing earlier records. */
// —— 扫描缓存区：从 4MB 开始一条条读，遇到空白记录就是上次断电时写到的位置 ——
    CacheEntry_t entry;
    // 临时存放读出的记录
    while (write_addr < CACHE_END_ADDR) {
        // 从缓存起点一直扫到 8MB
        SPI_FLASH_BufferRead((uint8_t *)&entry, write_addr, sizeof(entry));
        // 读一条记录
        if (is_erased(&entry, sizeof(entry)))
        // 这条是全 0xFF：说明还没写过，这里就是追加位置，停止扫描
            break;
        write_addr += sizeof(entry);
        // 不是空白：写指针后移一条
        if (write_addr % CACHE_SECTOR_SIZE == 0)
        // 每扫过一个 4KB 扇区
            HAL_IWDG_Refresh(&hiwdg);
            // 喂一次狗：扫描 4MB 可能要几百毫秒，不喂狗有被看门狗复位的风险
    }

    Log_Obj log;
    // 临时存放读出的日志
    while (log_write_offset + sizeof(log) <= CACHE_START_ADDR) {
        // 扫描日志区：从 0 扫到 4MB，找第一条空白日志
        SPI_FLASH_BufferRead((uint8_t *)&log, log_write_offset, sizeof(log));
        // 读一条日志
        if (is_erased(&log, sizeof(log)))
        // 全 0xFF：写到这里，停止扫描
            break;
        log_write_offset += sizeof(log);
        // 日志写指针后移一条
        if (log_write_offset % (64U * sizeof(log)) == 0)
        // 每扫过 64 条日志喂一次狗
            HAL_IWDG_Refresh(&hiwdg);
            // 喂狗
    }
    initialized = 1;
    // 扫描完成，标记已初始化
}

int FlashCache_Write(const char *json, uint16_t len)
// 写一条断网缓存：json=内容，len=长度；成功返回 0，失败返回 -1
{
    CacheEntry_t entry;
    if (!initialized || !json || len == 0 || len > sizeof(entry.data))
    // 未初始化 / 内容为空 / 长度超限：返回 -1
        return -1;

    memset(&entry, 0xFF, sizeof(entry));
    // 整条记录先填 0xFF（保持空白态，最后才写魔数）
    entry.timestamp = HAL_GetTick();
    // 记录写入时间戳
    entry.data_len = len;
    // 记录数据长度
    memcpy(entry.data, json, len);
    // 拷贝 JSON 内容

    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁
    if (write_addr >= CACHE_END_ADDR) {
        // 缓存分区已写满（到 8MB）：返回 -1
        xSemaphoreGive(flash_mutex);
        return -1;
    }
    uint32_t address = write_addr;
    // 记下本次写入地址
    CacheEntry_t check;
    // 回读校验用缓冲区
    SPI_FLASH_BufferRead((uint8_t *)&check, address, sizeof(check));
    // 先读一遍目标地址：确认是空白（不能覆盖旧数据）
    if (!is_erased(&check, sizeof(check))) {
        // 不是空白：拒绝写入，返回 -1
        xSemaphoreGive(flash_mutex);
        return -1;
    }
    SPI_FLASH_BufferWrite((uint8_t *)&entry, address, sizeof(entry));
    // 写入整条记录（此时 magic 还是 0xFFFFFFFF，掉电也不会被当成有效记录）
    SPI_FLASH_BufferRead((uint8_t *)&check, address, sizeof(check));
    // 回读校验
    if (memcmp(&entry, &check, sizeof(entry)) == 0) {
        // 回读和写入完全一致
        entry.magic = MAGIC_VALID;
        // 校验通过后再把 magic 改成有效值 0xDEADBEEF（最后一步写魔数，保证原子性）
        SPI_FLASH_BufferWrite((uint8_t *)&entry.magic, address, sizeof(entry.magic));
        // 只写 magic 这 4 个字节
        SPI_FLASH_BufferRead((uint8_t *)&check.magic, address, sizeof(check.magic));
        // 再回读 magic 确认写进去了
    }
    if (!is_erased(&check, sizeof(check)))
    // 只要记录被写过（不再是空白）就推进写指针，避免下次重复写同一位置
        write_addr += sizeof(entry);
        // 写指针后移一条
    xSemaphoreGive(flash_mutex);
    // 释放互斥锁
    return check.magic == MAGIC_VALID ? 0 : -1;
    // magic 是有效值才算成功，返回 0 / -1
}

int FlashCache_Read(char *json, uint16_t capacity)
// 读一条待补传的缓存：成功返回数据长度，没有可读的返回 -1
{
    if (!initialized || !json)
    // 未初始化或缓冲区为空：返回 -1
        return -1;

    CacheEntry_t entry;
    // 临时存放读出的记录
    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁
    while (read_addr < write_addr) {
        // 读指针还没追上写指针：还有记录没读
        SPI_FLASH_BufferRead((uint8_t *)&entry, read_addr, sizeof(entry));
        // 读当前记录
        if (entry.magic != MAGIC_VALID || entry.data_len == 0 ||
            entry.data_len > sizeof(entry.data)) {
            read_addr += sizeof(entry);
            // 读指针后移一条，继续看下一条
            continue;
        }
        // 魔数不对（已发送或空白）或长度非法：跳过这条，读指针后移一条继续看下一条
        if (entry.data_len >= capacity)
        // 调用方给的缓冲区放不下：不读，返回 -1
            break;
        memcpy(json, entry.data, entry.data_len);
        // 拷贝 JSON 内容到调用方缓冲区
        json[entry.data_len] = '\0';
        // 补字符串结束符
        xSemaphoreGive(flash_mutex);
        // 释放互斥锁
        return entry.data_len;
        // 返回数据长度
    }
    xSemaphoreGive(flash_mutex);
    // 没有可读记录：释放锁并返回 -1
    return -1;
    // 返回 -1
}

int FlashCache_MarkSent(void)
// 把当前读指针指向的那条缓存标记为已发送（魔数改成 0），成功返回 0
{
    /* Only the MQTT task uses the cache. It calls this after matching PUBACK. */
    // 约定：只有 MQTT 任务用缓存，在收到 PUBACK 后才调用本函数
    uint32_t marker = MAGIC_SENT;
    // 标记值 0：表示已发送
    uint32_t check;
    // 回读校验用
    if (!initialized || read_addr >= write_addr)
    // 未初始化或没有待读记录：返回 -1
        return -1;

    xSemaphoreTake(flash_mutex, portMAX_DELAY);
    // 拿 Flash 互斥锁
    SPI_FLASH_BufferWrite((uint8_t *)&marker, read_addr, sizeof(marker));
    // 把记录开头的 magic 改成 0
    SPI_FLASH_BufferRead((uint8_t *)&check, read_addr, sizeof(check));
    // 回读确认
    if (check == marker)
    // 确实写成了 0
        read_addr += sizeof(CacheEntry_t);
        // 读指针后移一条（这条处理完了）
    xSemaphoreGive(flash_mutex);
    // 释放互斥锁
    return check == marker ? 0 : -1;
    // 返回 0 成功 / -1 失败
}
