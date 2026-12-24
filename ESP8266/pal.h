#ifndef PAL_H
// 头文件保护宏
#define PAL_H

#include <stdint.h>
// 标准整数类型

/* Keep the network credentials in the project-local header. */
// 网络凭据放在工程本地头文件 gateway_local.h 里（不提交到公共仓库）
#if __has_include("gateway_local.h")
// 如果存在 gateway_local.h 就包含它，里面是 WIFI_SSID / WIFI_PASS / BEMFA_UID
#include "gateway_local.h"
#else
// 没有本地配置文件时用空字符串占位，connect_mqtt 会直接跳过连接
#define WIFI_SSID ""
#define WIFI_PASS ""
#define BEMFA_UID ""
#endif
#define BEMFA_BROKER "bemfa.com"
// 巴法云 MQTT 服务器地址：bemfa.com，端口 9501（见 pal.c）
#define TOPIC_PUB "stm32"
// 发布/订阅的主题名：巴法云控制台里建的 "stm32" 主题

typedef enum {
    MQTT_LINK_OFFLINE,
    MQTT_LINK_CONFIG,
    MQTT_LINK_ESP_AT,
    MQTT_LINK_WIFI,
    MQTT_LINK_TCP,
    MQTT_LINK_BROKER,
    MQTT_LINK_ONLINE,
    MQTT_LINK_LOST
} MqttLinkStatus;

extern volatile MqttLinkStatus mqtt_link_status;

void MQTT_Init(void);
// MQTT 初始化（不复位模块）
void RE_MQTT_Init(void);
// MQTT 重新连接（先复位模块）
int MQTT_SendPing(void);
// 发送心跳 PINGREQ 并等 PINGRESP
int MQTT_PublishJson(const char *json);
// 发布 JSON 到巴法云主题

#endif
