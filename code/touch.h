#ifndef __TOUCH_H
// 头文件保护宏
#define __TOUCH_H

#include "stm32f4xx_hal.h"
// 包含 HAL 头文件：HAL_GPIO_WritePin 与 uint16_t 等类型


// LCD 引脚
#define LCD_RST_SET     HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET)
// LCD 复位脚 PA11：高=正常工作，低=复位
#define LCD_RST_CLR     HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET)
// LCD 复位脚拉低
#define LCD_RS_SET      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET)
// LCD 数据/命令选择脚 PB7：高=数据，低=命令
#define LCD_RS_CLR      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET)
// LCD 命令模式
#define LCD_CS_SET      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET)
// LCD 片选 PB6：低=选中
#define LCD_CS_CLR      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET)
// LCD 取消片选
#define LCD_LED_ON      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET)
// LCD 背光 PA8：高=亮

// 触摸引脚
#define TP_CS_SET       HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET)
// 触摸片选 PB10：低=选中
#define TP_CS_CLR       HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET)
// 触摸取消片选

// TOUCH
#define TP_CS_SET       HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET)
// 重复定义：与上面 17/18 行完全相同（历史遗留），保留不影响编译
#define TP_CS_CLR       HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET)
// 屏幕尺寸
#define LCD_W   320
// 屏幕宽度 320 像素（横屏）
#define LCD_H   240
// 屏幕高度 240 像素（横屏）



uint8_t TP_Get_Calibrated(uint16_t *x, uint16_t *y);
// 读触摸坐标并换算成屏幕像素坐标
void    TP_Init(void);
// 触摸初始化
uint16_t TP_ReadX(void);
// 读 X 通道原始 AD 值
uint16_t TP_ReadY(void);
// 读 Y 通道原始 AD 值

#endif
