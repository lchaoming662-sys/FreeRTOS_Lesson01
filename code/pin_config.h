#ifndef __PIN_CONFIG_H
#define __PIN_CONFIG_H

/*
 * pin_config.h —— 引脚配置占位文件（原参考工程遗留，当前为空）
 *
 * 说明：
 *   1. lcd.h 里 #include "pin_config.h"，所以这个文件必须存在，否则编译找不到头文件。
 *   2. 本工程的 LCD / 触摸引脚宏（LCD_RS/LCD_CS/LCD_RST/LCD_LED_ON/TP_CS 等）
 *      实际定义在 code/touch.h 里；按键/RS485/板载 LED 的引脚宏定义在 Core/Inc/main.h 里。
 *   3. 以后若要把引脚定义单独抽出来集中管理，可以挪到这里，再让 touch.h / lcd.h 引用。
 */

#endif /* __PIN_CONFIG_H */
