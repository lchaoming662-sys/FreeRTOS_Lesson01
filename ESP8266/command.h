#ifndef COMMAND_H
// 头文件保护宏
#define COMMAND_H

#include <stdint.h>
// 标准整数类型

uint8_t RingBuf_Read(uint8_t *out);
// 从环形缓冲区读 1 个字节
void RingBuf_Clear(void);
// 清空环形缓冲区
void ESP_RxStart(void);
// 启动 USART1 的 DMA + 空闲中断接收

#endif
