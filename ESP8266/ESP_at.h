#ifndef __ESP_AT_H__
// 头文件保护宏
#define __ESP_AT_H__

#include <stdint.h>
// 标准整数类型：uint32_t

typedef enum {
    // AT 指令执行结果枚举：
    //   ESP_OK=0      成功，收到期望应答
    //   ESP_ERROR=1   失败，收到 ERROR/FAIL 或串口发送失败
    //   ESP_TIMEOUT=2 超时，指定时间内没等到期望应答
    ESP_OK      = 0,
    ESP_ERROR   = 1,
    ESP_TIMEOUT = 2
} ESP_Status_t;

// 通用 AT 指令发送（带超时和期望应答）
ESP_Status_t ESP_SendCmd(const char *cmd, const char *expected_ack, uint32_t timeout_ms);
// 发送 AT 指令并等待期望应答（带超时）

// 简化版：发指令等 "OK"
ESP_Status_t ESP_SendCmd_OK(const char *cmd, uint32_t timeout_ms);
// 简化版：发指令等 "OK"
int ESP_WaitFor(const char *keyword, uint32_t timeout_ms);
// 在接收缓冲区里等待某个关键字出现（预留接口）

#endif
