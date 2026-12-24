#include "main.h"
// 包含工程主头文件：HAL 类型、引脚宏、Error_Handler
#include "FreeRTOS.h"
// FreeRTOS 基础定义（TickType_t、pdMS_TO_TICKS 等）
#include "task.h"
// FreeRTOS 任务 API：xTaskCreate / vTaskDelay / xTaskGetTickCount
#include "queue.h"
// FreeRTOS 队列 API：xQueueCreate / xQueueReceive / xQueueSend
#include "semphr.h"
// FreeRTOS 信号量 API：xSemaphoreCreateMutex / Take / Give
#include "iwdg.h"
// 看门狗句柄 hiwdg 声明（喂狗用）
#include "lcd.h"
// LCD 驱动接口：LCD_Init 等
#include "touch.h"
// 触摸屏驱动接口：TP_Init 等
#include "lvgl.h"
// LVGL 图形库总入口
#include "lv_port_disp.h"
// LVGL 显示移植层：lv_port_disp_init
#include "lv_port_indev.h"
// LVGL 输入移植层：lv_port_indev_init
#include "page_main.h"
// 界面页面：page_main_create / page_main_update_data 等
#include "modbus.h"
// Modbus 主机：Modbus_Poll_AllDev / Modbus_Upload_Json
#include "pal.h"
// 平台参数：WiFi/巴法云配置，MQTT 初始化入口
#include "Taskhandel.h"
#include "gateway_diagnostics.h"
// 本文件的任务函数声明与全局变量声明
#include "flash.h"
// Flash 上层：日志 Log_Write、断网缓存 FlashCache_*
#include <stdio.h>
// 标准输入输出：snprintf
#include <math.h>
// 数学库：lroundf 四舍五入

TickType_t idle_tick;
// 空闲计时起点：UI 任务用来判断“10s 无动作就息屏”
uint8_t lcd_bl_en = 1;
// 背光状态标志：1=亮 0=熄
uint8_t power_on_lock = 1;
// 上电锁定标志：1=刚上电，暂不允许息屏
TickType_t power_tick;
// 上电时刻：用于计算开机运行时长
lv_obj_t *main_scr;
// 主界面根对象：page_main_create() 创建后赋给它

QueueHandle_t data_queue;
// 数据队列：Modbus 任务写入采集数据，MQTT 任务读取上报（长度 1 覆盖写）
QueueHandle_t lvgl_data_queue;
// LVGL 数据队列：Modbus 任务写入，UI 任务读取刷新界面（长度 1 覆盖写）
SemaphoreHandle_t uart1_mutex;
// USART1 互斥锁：AT / MQTT 任务共用 ESP8266 串口，必须互斥
volatile uint8_t g_mqtt_connected;
// MQTT 连接状态：1=在线 0=离线，AT 任务和 MQTT 任务都会读写，加 volatile 防优化
#if GATEWAY_EXTERNAL_FLASH_ENABLED
static volatile uint32_t cache_write_failures;
#endif
// Flash 缓存写入失败计数：只在本文件内部统计，调试时看它判断缓存是否写坏

void Modbus(void *argument)
// Modbus 任务：每 800ms 轮询一次全部传感器，读到数据就打包发队列
{
    (void)argument;
    // 未使用任务参数，显式丢弃避免编译警告
    for (;;) {
        // 任务主循环：FreeRTOS 任务不能返回，必须死循环
        Modbus_Poll_AllDev();
        vTaskDelay(pdMS_TO_TICKS(800));
        // 延时 800ms 再下一轮：给 RS485 总线和传感器留出响应时间
    }
}

void MQTT(void *argument)
// MQTT 任务：从 data_queue 取最新数据，在线就发布，离线就写 Flash 缓存
{
    (void)argument;
    // 未使用任务参数
    Data_t sample;
    // 存放从队列取出的采样数据
    for (;;) {
        // 任务主循环
        const BaseType_t has_sample = xQueueReceive(data_queue, &sample, pdMS_TO_TICKS(1000));
        // 最多等 1000ms 取一条数据：超时也继续往下走，以便在线时补传 Flash 缓存
        int length = 0;
        // MQTT_PublishJson 返回的长度/状态
        char json[96];
        // JSON 字符串缓冲区：96 字节足够放温度、湿度、光照三个字段
        if (has_sample == pdPASS) {
            // 取到新数据才拼 JSON
            /* Fixed-point formatting keeps newlib-nano float printf optional. */
            // 不用 %f 浮点格式化：newlib-nano 默认不带浮点 printf，改成整数+小数位手工拼
            long temperature = lroundf(sample.temp * 10.0f);
            // 温度放大 10 倍取整：例如 25.6℃ -> 256
            unsigned long abs_temperature = temperature < 0 ? -temperature : temperature;
            // 取温度的绝对值，符号单独处理（避免负数取模出问题）
            unsigned long humidity = lroundf(sample.shi * 10.0f);
            // 湿度放大 10 倍取整
            length = snprintf(json, sizeof(json),
                "{\"temperature\":%s%lu.%lu,\"shidu\":%lu.%lu",
                temperature < 0 ? "-" : "", abs_temperature / 10U, abs_temperature % 10U,
                humidity / 10U, humidity % 10U);
            if (length <= 0 || (size_t)length >= sizeof(json))
                continue;

            const size_t prefix_len = length;
            if (sample.valid & SAMPLE_LIGHT)
                length += snprintf(json + prefix_len, sizeof(json) - prefix_len,
                                   ",\"light\":%lu}", (unsigned long)lroundf(sample.light));
            else
                length += snprintf(json + prefix_len, sizeof(json) - prefix_len, "}");
            if (length <= 0 || (size_t)length >= sizeof(json))
            // 检查 snprintf 是否成功、有没有被截断：失败或截断就丢掉这条数据
                continue;
        }

        int published = 0;
        // 本次实时数据是否发布成功：0=未发布（离线或失败）
        if (g_mqtt_connected) {
            // 只有 MQTT 在线时才尝试发送
            xSemaphoreTake(uart1_mutex, portMAX_DELAY);
            // 拿 USART1 互斥锁：接下来要独占 ESP8266 串口
#if GATEWAY_EXTERNAL_FLASH_ENABLED
            if (g_mqtt_connected) {
                // 拿到锁后再确认一次在线状态（可能在等锁期间断线了）
                for (unsigned sent = 0; sent < 5; ++sent) {
                    // 最多补传 5 条 Flash 缓存：每次循环读一条、发一条、标记一条
                    char cached[128];
                    // 缓存内容缓冲区：128 字节，和 Flash 里 CacheEntry_t 的 data 字段等长
                    if (FlashCache_Read(cached, sizeof(cached)) < 0)
                    // 从 Flash 缓存分区读一条未发送的记录，没有更多（<0）就跳出
                        break;
                    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
                    // 绿灯亮（PB4=0）：表示正在补传
                    if (!MQTT_PublishJson(cached)) {
                        // 通过 MQTT 发布这条缓存；失败说明连接断了
                        g_mqtt_connected = 0;
                        // 发布失败：标记离线，跳出补传循环
                        break;
                    }
                    if (FlashCache_MarkSent() != 0)
                    // 发布成功：把这条缓存标记为已发送（改魔数），失败就跳出
                        break;
                }
                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
                // 补传结束：绿灯灭（PB4=1）
            }
#endif
            if (length > 0 && g_mqtt_connected) {
                // 补传完后如果还连着、且有新数据，就发实时数据
                published = MQTT_PublishJson(json);
                // 发布实时 JSON，返回 1 成功 / 0 失败
                if (!published) {
                    g_mqtt_connected = 0;
                    mqtt_link_status = MQTT_LINK_LOST;
                }
            }
            xSemaphoreGive(uart1_mutex);
            // 释放 USART1 互斥锁
        }

#if GATEWAY_EXTERNAL_FLASH_ENABLED
        if (length > 0 && !published && FlashCache_Write(json, length) != 0)
        // 没发出去（离线或失败）且有数据：写入 Flash 断网缓存，等联网后补传
            ++cache_write_failures;
            // 写缓存失败只累加计数，不影响任务继续跑
#endif
    }
}

void AT(void *argument)
// AT 任务：负责 ESP8266 联网、MQTT 连接和心跳保活
{
    (void)argument;
    // 未使用任务参数
    xSemaphoreTake(uart1_mutex, portMAX_DELAY);
    // 拿 USART1 互斥锁：初始化 MQTT 要独占串口
    MQTT_Init();
    // MQTT 初始化：连 WiFi、建 TCP、发 CONNECT、订阅主题（内部实现见 pal.c / ESP_at.c）
    xSemaphoreGive(uart1_mutex);
    // 释放互斥锁

    unsigned failures = 0;
    // 连续心跳失败计数：连续 3 次失败就判定掉线
    for (;;) {
        // 任务主循环
        vTaskDelay(pdMS_TO_TICKS(10000));
        // 每 10s 检查一次连接状态
        xSemaphoreTake(uart1_mutex, portMAX_DELAY);
        // 拿 USART1 互斥锁：心跳/重连都要用串口
        if (!g_mqtt_connected) {
            // 当前不在线：尝试重新连接
            failures = 0;
            // 重连前把失败计数清零
            RE_MQTT_Init();
            // RE_MQTT_Init：重新走一遍联网 + MQTT 握手流程
        } else if (MQTT_SendPing()) {
            // 在线：发 PINGREQ 心跳，收到 PINGRESP 算成功
            failures = 0;
            // 心跳成功：失败计数清零
        } else if (++failures >= 3) {
            // 心跳失败：累计到 3 次
            g_mqtt_connected = 0;
            // 判定掉线，交给下一轮重连
            mqtt_link_status = MQTT_LINK_LOST;
            Log_Write(LOG_WARN, "MQTT heartbeat timeout");
            // 往 Flash 日志区写一条 WARN 日志：MQTT 心跳超时
        }
        uint8_t online = g_mqtt_connected;
        // 取出当前在线状态，用来点灯
        xSemaphoreGive(uart1_mutex);
        // 释放 USART1 互斥锁
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, online ? GPIO_PIN_RESET : GPIO_PIN_SET);
        // 红灯（PB3）：离线亮（低电平点亮），在线灭
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, online ? GPIO_PIN_SET : GPIO_PIN_RESET);
        // 在线指示灯（PA15）：在线亮，离线灭
    }
}

void UI(void *argument)
// UI 任务：初始化 LCD/触摸/LVGL，创建界面，然后循环刷新界面
{
    (void)argument;
    // 未使用任务参数
    Data_t disp_data;
    // 存放从 lvgl_data_queue 取出的显示数据

    LCD_Init();
    // 初始化 LCD（ILI9341）：复位、读 ID、配置寄存器、清屏
    TP_Init();
    // 初始化触摸屏（XPT2046）：读校准参数、配置 SPI
    lv_init();
    // 初始化 LVGL 内核：内存池、对象系统、默认主题
    lv_port_disp_init();
    // 初始化 LVGL 显示驱动：注册刷新回调、注册显示缓冲
    lv_port_indev_init();
    // 初始化 LVGL 输入驱动：注册触摸读取回调

    main_scr = page_main_create();		//屏幕界面
    // 创建主界面：三张数据卡片 + 状态栏 + 日志页，返回根对象
    lv_scr_load(main_scr);
    // 把主界面加载为当前活动屏幕
    idle_tick = xTaskGetTickCount();				//加载界面
    // 记录空闲计时起点：刚加载界面算一次操作，重置息屏倒计时

    uint32_t start_tick = xTaskGetTickCount();
    // 记录 UI 任务启动时刻：用来算“运行时长”
    
    uint8_t  last_status = 0xFF;      // 记录上一次的 MQTT 状态
    // 上一次显示的 MQTT 状态：初值 0xFF 保证第一次一定刷新
    uint32_t last_uptime  = 0xFFFFFFFF; // 记录上一次的运行时间    魔法数
    // 上一次显示的运行秒数：初值 0xFFFFFFFF 保证第一次一定刷新
		
	
	while (1)				//任务函数 不会退出该函数 故局部变量不会被清空
	// UI 任务主循环：任务函数不会退出，所以局部变量一直保留
    {
		
				// 空闲10s无动作 → 息屏
        if(lcd_bl_en == 1 && (xTaskGetTickCount() - idle_tick >= pdMS_TO_TICKS(10000)))
        // 背光亮着且距上次操作已满 10s：关闭背光息屏
        {
            HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_RESET);
            // PA8 输出低电平：关闭 LCD 背光
            lcd_bl_en = 0;
            // 记录背光状态为熄
        }

        // 数据变化 则亮屏 + 重置计时   
        if (xQueueReceive(lvgl_data_queue, &disp_data, 0) == pdPASS)
        // 非阻塞地从 LVGL 数据队列取一条最新数据（没有就跳过）
        {
            page_main_update_data(disp_data.temp, disp_data.shi, disp_data.light, disp_data.valid);
            // 把温度/湿度/光照更新到界面三张卡片上

        }

        // MQTT连接状态变更也刷新亮屏
        const uint8_t link_status = mqtt_link_status;
        if (link_status != last_status)
        // MQTT 连接状态发生变化
        {
            last_status = link_status;
            // 记住新状态，避免重复刷新
						page_main_update_status(g_mqtt_connected);				//更新ui状态显示
						// 更新界面上的在线/离线状态显示
					
            idle_tick = xTaskGetTickCount();
            // 状态变化算一次操作：重置息屏计时
            HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_SET);
            // 点亮背光
            lcd_bl_en = 1;
            // 记录背光状态为亮
        }

				
				//更新运行时间
        uint32_t uptime = (xTaskGetTickCount() - start_tick) / configTICK_RATE_HZ;			//秒数
        // 计算开机至今的秒数：tick 差 / 每秒 tick 数
        if (uptime != last_uptime)
        // 秒数变了才刷新界面，避免每 5ms 都重绘
        {
            last_uptime = uptime;
            page_main_update_uptime(uptime);					//更新ui时间显示
            // 把运行时长更新到界面状态栏
        }
				
        lv_timer_handler();			//5毫秒刷新函数
        // LVGL 主循环处理函数：刷新脏区域、处理动画和输入事件
        vTaskDelay(pdMS_TO_TICKS(5));
        // 让出 CPU 5ms，其他任务才能运行
    }
}


/*看门狗任务 3秒喂一次狗 溢出时间是20秒*/
// 看门狗任务：每 3s 喂一次狗，IWDG 溢出时间是 20s
void Dog_task(void *argument)
// 看门狗任务入口
{
    (void)argument;
    // 未使用任务参数
	
	while(1)
	// 任务主循环
	{
		HAL_IWDG_Refresh(&hiwdg);			//3秒喂一次狗 溢出时间是20秒     俗称喂狗：将倒计时计数器重置为初始值，阻止看门狗复位。
		// 喂狗：把 IWDG 计数器重置回重装值，防止 20s 后复位
		vTaskDelay(pdMS_TO_TICKS(3000));
		// 延时 3000ms 后再喂下一次
	}
}
