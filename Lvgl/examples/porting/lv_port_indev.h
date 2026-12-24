
/**
 * @file lv_port_indev_templ.h
 *
 */

/*Copy this file as "lv_port_indev.h" and set this value to "1" to enable content*/
#if 1
// 总开关：改成 0 则头文件不生效

#ifndef LV_PORT_INDEV_TEMPL_H
// 头文件保护宏
#define LV_PORT_INDEV_TEMPL_H

#ifdef __cplusplus
extern "C" {
    // C++ 编译时按 C 链接规则处理
#endif

/*********************
 *      INCLUDES
 *********************/
#include "lvgl.h"
// LVGL 总头文件

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void lv_port_indev_init(void);
// 初始化 LVGL 输入移植层：注册触摸屏设备

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_PORT_INDEV_TEMPL_H*/

#endif /*Disable/Enable content*/
