#ifndef PAGE_MAIN_H
// 头文件保护宏
#define PAGE_MAIN_H

#include "lvgl.h"
// LVGL 总头文件：lv_obj_t 等类型
lv_obj_t *page_main_create(void);
// 创建主监控页面，返回根对象
void page_main_update_data(float temp, float humi, float light, uint8_t valid);
// 更新界面上的温度/湿度/光照数值与进度条
void page_main_update_status(uint8_t connected);
// 更新底部状态栏的在线/离线显示
void page_main_update_cache(uint16_t count);
// 更新缓存条数显示（预留接口，当前界面未使用）
void page_main_update_uptime(uint32_t seconds);
// 更新底部状态栏的运行时长显示
#endif
