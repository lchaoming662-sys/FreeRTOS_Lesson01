#include "ESP_at.h"
// 本文件头文件：ESP_Status_t 枚举与函数声明
#include "command.h"
// 环形缓冲区接口：RingBuf_Clear / RingBuf_Read
#include "usart.h"
// USART 头文件：huart1 句柄（ESP8266 串口）
#include "FreeRTOS.h"
// FreeRTOS 基础定义
#include "task.h"
// FreeRTOS 任务 API：vTaskDelay
#include <string.h>
// 字符串函数：strlen / strcmp

ESP_Status_t ESP_SendCmd(const char *cmd, const char *expected_ack, uint32_t timeout_ms)
// 发送一条 AT 指令并等待期望应答：cmd=指令字符串，expected_ack=期望的整行应答，timeout_ms=超时毫秒
{
    RingBuf_Clear();
    // 先清空接收环形缓冲区：丢掉上一条指令残留的应答，避免串台
    if (HAL_UART_Transmit(&huart1, (const uint8_t *)cmd, strlen(cmd), 1000) != HAL_OK)
    // 通过 USART1 阻塞发送指令（超时 1000ms），失败直接返回 ESP_ERROR
        return ESP_ERROR;

    char line[128];
    // 行缓冲：把收到的字节拼成一行，最多 128 字节
    uint16_t used = 0;
    // 当前行已存了多少字节
    uint32_t start = HAL_GetTick();
    // 记录开始等待的时刻
    while (HAL_GetTick() - start < timeout_ms) {
        // 在超时时间内不断读串口
        uint8_t ch;
        if (!RingBuf_Read(&ch)) {
            // 从环形缓冲区读一个字节；读不到说明还没收到新数据
            vTaskDelay(1);
            // 让出 CPU 1ms，等中断把数据填进来
            continue;
        }
        if (ch == '>' && strcmp(expected_ack, ">") == 0)
        // ESP8266 对 AT+CIPSEND 等指令会回 '>' 提示符（后面不带换行），单独判断
            return ESP_OK;
            // 收到 '>' 且期望应答就是 '>'，立即返回成功
        if (ch == '\n') {
            // 收到换行符：一行结束，开始比较
            line[used] = '\0';
            // 给行缓冲补上字符串结束符
            if (strcmp(line, expected_ack) == 0)
            // 整行和期望应答完全一致：返回成功
                return ESP_OK;
            if (strcmp(line, "ERROR") == 0 || strcmp(line, "FAIL") == 0)
            // 收到 ERROR 或 FAIL：说明指令执行失败，立即返回错误（不用等到超时）
                return ESP_ERROR;
            used = 0;
            // 行缓冲下标清零，准备接收下一行
        } else if (ch != '\r' && used < sizeof(line) - 1U) {
            // 忽略 '\r'，其余字符存入行缓冲（防越界）
            line[used++] = ch;
        }
    }
    return ESP_TIMEOUT;
    // 超时时间内没等到期望应答：返回超时
}

ESP_Status_t ESP_SendCmd_OK(const char *cmd, uint32_t timeout_ms)
// 简化版：发指令只等 "OK"
{
    return ESP_SendCmd(cmd, "OK", timeout_ms);
    // 直接调用 ESP_SendCmd，期望应答传 "OK"
}
