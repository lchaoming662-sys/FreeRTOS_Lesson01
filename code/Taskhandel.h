#ifndef TASKHANDEL_H
// 头文件保护宏
#define TASKHANDEL_H
#include "stdint.h"
// 包含 stdint.h：uint8_t/uint32_t 等标准类型



void Dog_task(void *argument);
// 看门狗任务：每 3s 喂一次狗
void MQTT(void *argument);
// MQTT 任务：上报数据 + 补传 Flash 缓存
void AT(void *argument);
// AT 任务：ESP8266 联网 + MQTT 连接/心跳
void UI(void *argument);
// UI 任务：LCD/触摸/LVGL 初始化 + 界面刷新
void Modbus(void *argument);
// Modbus 任务：轮询 RS485 传感器
void page_log_refresh(void);
// 刷新日志页（声明保留，实现在界面模块）


// 温湿度数据结构体

#define SAMPLE_TEMP_HUMIDITY 0x01U
#define SAMPLE_LIGHT 0x02U

typedef struct {
    // 采集数据结构：Modbus 读到的温湿度光照，通过队列在各任务间传递
    float temp;   // 温度
    // 温度，单位 ℃
    float shi;    // 湿度
    // 湿度，单位 %RH
	 float light;   //02#光照
	 // 光照，单位 lux（来自 0x02 从机）
    uint8_t valid;
} Data_t;



#endif
