#include "pal.h"
// 本文件头文件：MQTT_Init / MQTT_SendPing / MQTT_PublishJson 声明与 WiFi/巴法云宏
#include "ESP_at.h"
// AT 指令封装：ESP_SendCmd_OK
#include "command.h"
// 环形缓冲区：RingBuf_Read / RingBuf_Clear
#include "flash.h"
// Flash 上层：Log_Write 写日志
#include "usart.h"
// USART 头文件：huart1 句柄
#include "FreeRTOS.h"
// FreeRTOS 基础定义
#include "task.h"
// FreeRTOS 任务 API：vTaskDelay
#include <stdio.h>
// 标准输入输出：snprintf
#include <string.h>
// 字符串函数：memcpy / memcmp / strlen

volatile MqttLinkStatus mqtt_link_status;
static uint16_t packet_id;
// MQTT 报文标识符（Packet Identifier）：每发一条 PUBLISH 自增 1，用来和 PUBACK 对应

static int send_bytes(const void *data, uint16_t length)
// 底层发送：通过 USART1 把 data 发出去，成功返回 1，失败返回 0
{
    return HAL_UART_Transmit(&huart1, data, length, 1000) == HAL_OK;
    // HAL_UART_Transmit 阻塞发送，超时 1000ms，比较结果是否 HAL_OK
}

static int receive_bytes(uint8_t *data, uint16_t length, uint32_t timeout_ms)
// 底层接收：从环形缓冲区读满 length 个字节，成功返回 1，超时返回 0
{
    uint32_t start = HAL_GetTick();
    // 记录开始时刻
    uint16_t received = 0;
    // 已经收到的字节数
    while (received < length && HAL_GetTick() - start < timeout_ms) {
        // 没收满且没超时就继续读
        if (RingBuf_Read(&data[received]))
        // 从环形缓冲区读一个字节放进 data
            ++received;
            // 读到了，计数加一
        else
            vTaskDelay(1);
            // 暂时没数据，让出 CPU 1ms 等串口中断填数据
    }
    return received == length;
    // 收满 length 个字节才算成功
}

static void connect_mqtt(int reset_module)
// 连接 MQTT：reset_module=1 表示先复位 ESP8266 再重连（用于掉线恢复）
{
    g_mqtt_connected = 0;
    mqtt_link_status = MQTT_LINK_CONFIG;
    // 先把状态置为离线：连接过程中不允许 MQTT 任务发数据
    if (WIFI_SSID[0] == '\0' || BEMFA_UID[0] == '\0')
    // WiFi 名或巴法云 UID 为空（没配置）：直接返回，不尝试连接
        return;

    mqtt_link_status = MQTT_LINK_ESP_AT;
    vTaskDelay(pdMS_TO_TICKS(1100));
    // 退出透传模式需要至少 1s 的静默时间：先等 1.1s
    if (!send_bytes("+++", 3))
    // 发 "+++"（不带回车换行）：让 ESP8266 从透传模式退回 AT 指令模式
        return;
    vTaskDelay(pdMS_TO_TICKS(1100));
    // 再等 1.1s 让模块处理完退出透传

    if (reset_module) {
        // 需要复位模块（重连场景）
        if (ESP_SendCmd_OK("AT+RST\r\n", 2000) != ESP_OK)
        // AT+RST 软复位 ESP8266，等它回 OK
            return;
        vTaskDelay(pdMS_TO_TICKS(1500));
        // 复位后等 1.5s 让模块启动完成
    }
    if (ESP_SendCmd_OK("AT\r\n", 2000) != ESP_OK ||
        ESP_SendCmd_OK("ATE0\r\n", 2000) != ESP_OK ||
        ESP_SendCmd_OK("AT+CWMODE=1\r\n", 2000) != ESP_OK)
        return;
        // 依次发：AT（测试通信）-> ATE0（关回显）-> AT+CWMODE=1（设为 Station 模式），任意一步失败就返回

    mqtt_link_status = MQTT_LINK_WIFI;
    char join[128];
    int n = snprintf(join, sizeof(join), "AT+CWJAP=\"%s\",\"%s\"\r\n", WIFI_SSID, WIFI_PASS);
    if (n < 0 || (size_t)n >= sizeof(join) || ESP_SendCmd_OK(join, 15000) != ESP_OK)
        return;

    mqtt_link_status = MQTT_LINK_TCP;
    if (ESP_SendCmd_OK("AT+CIPMUX=0\r\n", 2000) != ESP_OK ||
        ESP_SendCmd_OK("AT+CIPSTART=\"TCP\",\"" BEMFA_BROKER "\",9501\r\n", 6000) != ESP_OK ||
        ESP_SendCmd_OK("AT+CIPMODE=1\r\n", 2000) != ESP_OK ||
        ESP_SendCmd("AT+CIPSEND\r\n", ">", 5000) != ESP_OK)
        return;

    mqtt_link_status = MQTT_LINK_BROKER;
    /* MQTT 3.1.1 CONNECT: clean session, 120-second keepalive. */
    static const uint8_t header[] = {0, 4, 'M', 'Q', 'T', 'T', 4, 2, 0, 120};
    const size_t uid_len = sizeof(BEMFA_UID) - 1U;
    uint8_t packet[128];
    if (uid_len > sizeof(packet) - 4U - sizeof(header))
        return;
    packet[0] = 0x10;
    packet[1] = sizeof(header) + 2U + uid_len;
    memcpy(packet + 2, header, sizeof(header));
    packet[2 + sizeof(header)] = 0;
    packet[3 + sizeof(header)] = uid_len;
    memcpy(packet + 4 + sizeof(header), BEMFA_UID, uid_len);

    uint8_t ack[4];
    // 接收 CONNACK 的 4 字节缓冲区
    RingBuf_Clear();
    // 清空接收缓冲区，丢掉之前残留的数据
    if (send_bytes(packet, 4U + sizeof(header) + uid_len) &&
        receive_bytes(ack, sizeof(ack), 3000) &&
        ack[0] == 0x20 && ack[1] == 0x02 &&
        (ack[2] == 0x00 || ack[2] == 0x01) && ack[3] == 0x00) {
        /* Bemfa may set Session Present even when Clean Session was requested. */
            // 发送 CONNECT 并收到 CONNACK，且返回码为 0（连接被接受）
        packet_id = 0;
        // Packet Identifier 从 0 开始
        g_mqtt_connected = 1;
        mqtt_link_status = MQTT_LINK_ONLINE;
        // 标记 MQTT 在线：MQTT 任务看到它才会发数据
        Log_Write(LOG_INFO, "MQTT connected");
        // 写一条 INFO 日志：MQTT 已连接
    }
}

void MQTT_Init(void)
// MQTT 初始化入口（AT 任务启动时调用）：不复位模块直接连
{
    connect_mqtt(0);
    // 调用 connect_mqtt，reset_module=0
}

void RE_MQTT_Init(void)
// 重新连接 MQTT（掉线后 AT 任务调用）：先复位模块再连
{
    connect_mqtt(1);
    // 调用 connect_mqtt，reset_module=1
}

int MQTT_SendPing(void)
// 发送 MQTT 心跳 PINGREQ，等 PINGRESP：成功返回 1
{
    const uint8_t ping[] = {0xC0, 0x00};
    // PINGREQ 报文固定 2 字节：0xC0 0x00（类型 12、剩余长度 0）
    uint8_t pong[2];
    // 接收 PINGRESP 的缓冲区
    return send_bytes(ping, sizeof(ping)) &&
           receive_bytes(pong, sizeof(pong), 1000) &&
           pong[0] == 0xD0 && pong[1] == 0x00;
           // 收到 0xD0 0x00（PINGRESP）才算心跳成功
}

int MQTT_PublishJson(const char *json)
// 发布 JSON 字符串到巴法云主题：成功返回 1，失败返回 0
{
    uint8_t packet[256];
    // PUBLISH 报文缓冲区 256 字节
    const size_t topic_len = sizeof(TOPIC_PUB) - 1U;
    // 主题长度：TOPIC_PUB="stm32"，长度 5
    const size_t payload_len = strlen(json);
    // 负载长度：JSON 字符串长度
    size_t remaining = 4U + topic_len + payload_len;
    // 剩余长度 = 主题长度字段(2) + 主题(5) + PacketID(2) + 负载
    if (remaining > sizeof(packet) - 3U)
    // 报文总长超过缓冲区就放弃发送
        return 0;

    if (++packet_id == 0)
    // Packet Identifier 自增；MQTT 规定不能为 0，为 0 时再自增一次
        ++packet_id;
    size_t pos = 0;
    // 写指针从 0 开始
    packet[pos++] = 0x32;
    // 固定头第 1 字节：0x32 = PUBLISH（QoS 1，需要 PUBACK）
    do {
        // 剩余长度用 MQTT 变长编码：每字节 7 位，最高位表示后面还有字节
        uint8_t digit = remaining & 0x7F;
        // 取低 7 位
        remaining >>= 7;
        // 右移 7 位继续
        packet[pos++] = digit | (remaining ? 0x80 : 0);
        // 如果还有后续字节，最高位置 1
    } while (remaining);
    packet[pos++] = topic_len >> 8;
    // 主题长度高字节
    packet[pos++] = topic_len;
    // 主题长度低字节
    memcpy(packet + pos, TOPIC_PUB, topic_len);
    // 拷贝主题字符串
    pos += topic_len;
    packet[pos++] = packet_id >> 8;
    // Packet Identifier 高字节
    packet[pos++] = packet_id;
    // Packet Identifier 低字节
    memcpy(packet + pos, json, payload_len);
    // 拷贝 JSON 负载
    pos += payload_len;

    uint8_t ack[4];
    // 接收 PUBACK 的 4 字节缓冲区
    return send_bytes(packet, pos) &&
           receive_bytes(ack, sizeof(ack), 2000) &&
           ack[0] == 0x40 && ack[1] == 0x02 &&
           ack[2] == (uint8_t)(packet_id >> 8) && ack[3] == (uint8_t)packet_id;
           // PUBACK：0x40 0x02 + 和发送时一致的 Packet Identifier 才算成功
}
