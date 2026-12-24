#ifndef __LCD_H
// 头文件保护宏
#define __LCD_H

#include "stm32f4xx_hal.h"
// 包含 HAL 头文件：uint16_t 等类型与 HAL 函数声明
#include "pin_config.h"
// 包含 pin_config.h（目前是空文件，引脚宏实际定义在 touch.h）



void LCD_Init(void);
// LCD 初始化：复位、写寄存器序列、开显示、开背光
void LCD_Clear(uint16_t color);
// 全屏清屏
void LCD_SetWindows(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
// 设置写入窗口（列/行地址范围）
void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
// 矩形区域填充
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t color);
// 画单个像素
void LCD_DrawBigPoint(uint16_t x, uint16_t y, uint16_t color);
// 画 3x3 粗点
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
// Bresenham 画线
void LCD_ShowString(uint16_t x, uint16_t y, char *str, uint16_t color);
// 显示 ASCII 字符串
void LCD_WritePixels(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color_p, uint32_t pixel_count);
// 批量写像素（LVGL 刷新用）
#endif
