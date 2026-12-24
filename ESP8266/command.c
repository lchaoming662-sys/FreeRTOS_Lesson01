#include "command.h"
// 本文件头文件：环形缓冲区接口声明
#include "usart.h"
// USART 头文件：huart1 句柄
#include "FreeRTOS.h"
// FreeRTOS 基础定义
#include "task.h"
// FreeRTOS 任务 API

#define RX_RING_SIZE 1024U
// 环形缓冲区大小 1024 字节：ESP8266 一次上报的 MQTT 报文不会超过它

extern DMA_HandleTypeDef hdma_usart1_rx;
// USART1 接收 DMA 句柄（extern）：用来关掉半传输中断
static uint8_t dma_rx[256];
// DMA 接收缓冲 256 字节：HAL_UARTEx_ReceiveToIdle_DMA 直接往这里写
static uint8_t rx_ring[RX_RING_SIZE];
// 环形缓冲区：DMA 回调把数据搬进来，AT 解析任务从这里读
static volatile uint16_t read_index;
// 读下标（消费端）：下一个要读的位置
static volatile uint16_t write_index;
// 写下标（生产端）：下一个要写的位置；中断里修改，必须 volatile
static volatile uint32_t dropped_bytes;
// 因缓冲区满而丢弃的字节数：调试用，正常应为 0

void ESP_RxStart(void)
// 启动 ESP8266 串口接收：DMA + 空闲中断
{
    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart1, dma_rx, sizeof(dma_rx)) == HAL_OK)
    // HAL_UARTEx_ReceiveToIdle_DMA：收到数据或总线空闲时触发 RxEventCallback
        __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
        // 关掉 DMA 半传输中断（HT）：只要空闲中断，不要半满就回调，减少中断次数
}

void RingBuf_Clear(void)
// 清空环形缓冲区：把读下标追到写下标，相当于丢弃所有未读数据
{
    taskENTER_CRITICAL();
    // 进临界区：防止清空过程中被串口中断打断
    read_index = write_index;
    // 读下标 = 写下标：缓冲区变空
    taskEXIT_CRITICAL();
}

uint8_t RingBuf_Read(uint8_t *out)
// 从环形缓冲区读 1 个字节：读到返回 1，空返回 0
{
    taskENTER_CRITICAL();
    // 进临界区：读写下标要原子操作
    if (read_index == write_index) {
        // 读写下标相等说明缓冲区空
        taskEXIT_CRITICAL();
        return 0;
    }
    *out = rx_ring[read_index];
    // 取出当前字节
    read_index = (read_index + 1U) % RX_RING_SIZE;
    // 读下标前移一位，到末尾就回绕到 0
    taskEXIT_CRITICAL();
    return 1;
    // 返回 1 表示读到了字节
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
// HAL 串口空闲/DMA 接收完成回调：把 dma_rx 里新收的 size 个字节搬进环形缓冲区
{
    if (huart != &huart1)
    // 只处理 USART1，其他串口直接返回
        return;

    for (uint16_t i = 0; i < size; ++i) {
        // 逐个搬 size 个字节
        uint16_t next = (write_index + 1U) % RX_RING_SIZE;
        // 计算下一个写位置（环形回绕）
        if (next == read_index) {
            // 缓冲区满（下一个写位置撞上读位置）：丢数据
            dropped_bytes += size - i;
            // 统计丢弃的字节数：包括当前这个和后面剩下的
            break;
        }
        rx_ring[write_index] = dma_rx[i];
        // 把字节写进环形缓冲区
        write_index = next;
        // 写下标前移
    }
    ESP_RxStart();
    // 重新启动 DMA 接收：一次 ReceiveToIdle 只收一轮，必须重开才能继续收
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
// HAL 串口错误回调：溢出/帧错等错误导致接收停止时恢复接收
{
    if (huart == &huart1 && huart->RxState == HAL_UART_STATE_READY)
    // USART1 且接收状态已空闲（READY）
        ESP_RxStart();
        // 重新启动接收，保证串口不会因为一次错误就永久收不到数据
}
