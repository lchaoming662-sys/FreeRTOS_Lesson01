/**
 * @file lv_port_disp_templ.h
 *
 */

/*Copy this file as "lv_port_disp.h" and set this value to "1" to enable content*/
#if 1
// 总开关：改成 0 则头文件内容不生效

#ifndef LV_PORT_DISP_TEMPL_H
// 头文件保护宏
#define LV_PORT_DISP_TEMPL_H

#ifdef __cplusplus
extern "C" {
    // C++ 编译时按 C 链接规则处理
#endif

/*********************
 *      INCLUDES
 *********************/
#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
// 包含 LVGL 总头文件（两种包含方式写法不同但结果一样）
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/
/* Initialize low level display driver */
void lv_port_disp_init(void);
// 初始化 LVGL 显示移植层：创建缓冲并注册显示驱动

/* Enable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_enable_update(void);
// 允许 LVGL 刷新屏幕

/* Disable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_disable_update(void);
// 暂停 LVGL 刷新屏幕

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_PORT_DISP_TEMPL_H*/

#endif /*Disable/Enable content*/
