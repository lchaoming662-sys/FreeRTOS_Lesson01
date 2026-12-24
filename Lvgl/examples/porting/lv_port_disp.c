/**
 * @file lv_port_disp_templ.c
 *
 */

/*Copy this file as "lv_port_disp.c" and set this value to "1" to enable content*/
#if 1
// 总开关：改成 0 则本文件内容不参与编译

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
// 本文件头文件：声明 lv_port_disp_init 等
#include <stdbool.h>
// 标准布尔类型
#include "lcd.h"
// LCD 驱动接口：LCD_WritePixels（刷新回调里调用）
#include "touch.h"
// LCD 尺寸宏 LCD_W/LCD_H 定义在这里
/*********************
 *      DEFINES
 *********************/
#define MY_DISP_HOR_RES LCD_W
// 显示水平分辨率 = LCD 宽 320
#define MY_DISP_VER_RES LCD_H
// 显示垂直分辨率 = LCD 高 240

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_init(void);
// 私有函数声明：显示初始化（本工程为空实现）

static void disp_flush(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p);
// 私有函数声明：LVGL 刷新回调（把渲染好的像素刷到 LCD）
//static void gpu_fill(lv_disp_drv_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
//        const lv_area_t * fill_area, lv_color_t color);

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_disp_init(void)
// LVGL 显示驱动初始化：创建绘制缓冲 + 注册显示驱动
{
    /*-------------------------
     * Initialize your display
     * -----------------------*/
    disp_init();
    // 调用显示初始化（本工程 LCD 已在 UI 任务里初始化过，这里为空）

    /*-----------------------------
     * Create a buffer for drawing
     *----------------------------*/

    /**
     * LVGL requires a buffer where it internally draws the widgets.
     * Later this buffer will passed to your display driver's `flush_cb` to copy its content to your display.
     * The buffer has to be greater than 1 display row
     *
     * There are 3 buffering configurations:
     * 1. Create ONE buffer:
     *      LVGL will draw the display's content here and writes it to your display
     *
     * 2. Create TWO buffer:
     *      LVGL will draw the display's content to a buffer and writes it your display.
     *      You should use DMA to write the buffer's content to the display.
     *      It will enable LVGL to draw the next part of the screen to the other buffer while
     *      the data is being sent form the first buffer. It makes rendering and flushing parallel.
     *
     * 3. Double buffering
     *      Set 2 screens sized buffers and set disp_drv.full_refresh = 1.
     *      This way LVGL will always provide the whole rendered screen in `flush_cb`
     *      and you only need to change the frame buffer's address.
     */

    /* Example for 1) */
    static lv_disp_draw_buf_t draw_buf_dsc_1;
    // 绘制缓冲描述结构体
    static lv_color_t buf_1[MY_DISP_HOR_RES * 30];                          /*A buffer for 10 rows*/
    // 单缓冲：320×30 个像素（16 位色占 320*30*2 = 19200 字节）
    lv_disp_draw_buf_init(&draw_buf_dsc_1, buf_1, NULL, MY_DISP_HOR_RES * 30);   /*Initialize the display buffer*/
    // 初始化绘制缓冲：单缓冲模式（第二个参数传 NULL），缓冲大小 320*30 像素

//    /* Example for 2) */
//    static lv_disp_draw_buf_t draw_buf_dsc_2;
//    static lv_color_t buf_2_1[MY_DISP_HOR_RES * 10];                        /*A buffer for 10 rows*/
//    static lv_color_t buf_2_2[MY_DISP_HOR_RES * 10];                        /*An other buffer for 10 rows*/
//    lv_disp_draw_buf_init(&draw_buf_dsc_2, buf_2_1, buf_2_2, MY_DISP_HOR_RES * 10);   /*Initialize the display buffer*/

//    /* Example for 3) also set disp_drv.full_refresh = 1 below*/
//    static lv_disp_draw_buf_t draw_buf_dsc_3;
//    static lv_color_t buf_3_1[MY_DISP_HOR_RES * MY_DISP_VER_RES];            /*A screen sized buffer*/
//    static lv_color_t buf_3_2[MY_DISP_HOR_RES * MY_DISP_VER_RES];            /*Another screen sized buffer*/
//    lv_disp_draw_buf_init(&draw_buf_dsc_3, buf_3_1, buf_3_2,
//                          MY_DISP_VER_RES * LV_VER_RES_MAX);   /*Initialize the display buffer*/

    /*-----------------------------------
     * Register the display in LVGL
     *----------------------------------*/

    static lv_disp_drv_t disp_drv;                         /*Descriptor of a display driver*/
    // 显示驱动描述结构体
    lv_disp_drv_init(&disp_drv);                    /*Basic initialization*/
    // 把驱动结构体清零并填默认值

    /*Set up the functions to access to your display*/

    /*Set the resolution of the display*/
    disp_drv.hor_res = MY_DISP_HOR_RES;
    // 告诉 LVGL 屏幕宽度 320
    disp_drv.ver_res = MY_DISP_VER_RES;
    // 告诉 LVGL 屏幕高度 240
		
//		disp_drv.sw_rotate = 1;                    // 开启软件旋转
//lv_disp_t *disp = lv_disp_drv_register(&disp_drv);
//lv_disp_set_rotation(disp, LV_DISP_ROT_90); // 横屏

    /*Used to copy the buffer's content to the display*/
    disp_drv.flush_cb = disp_flush;
    // 注册刷新回调：LVGL 画完一块区域就调 disp_flush 把它刷到屏幕

    /*Set a display buffer*/
    disp_drv.draw_buf = &draw_buf_dsc_1;
    // 把绘制缓冲挂到驱动上

    /*Required for Example 3)*/
    //disp_drv.full_refresh = 1;

    /* Fill a memory array with a color if you have GPU.
     * Note that, in lv_conf.h you can enable GPUs that has built-in support in LVGL.
     * But if you have a different GPU you can use with this callback.*/
    //disp_drv.gpu_fill_cb = gpu_fill;

    /*Finally register the driver*/
    lv_disp_drv_register(&disp_drv);
    // 把显示驱动注册进 LVGL：之后 lv_timer_handler 就会调用刷新回调
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/*Initialize your display and the required peripherals.*/
static void disp_init(void)
// 显示初始化（空实现：LCD 已在 LCD_Init 里完成初始化）
{
    /*You code here*/
}

volatile bool disp_flush_enabled = true;
// 刷新使能标志：true 允许刷屏，false 暂停刷屏（可做息屏/切页过渡）

/* Enable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_enable_update(void)
// 允许刷新屏幕
{
    disp_flush_enabled = true;
    // 标志置 true
}

/* Disable updating the screen (the flushing process) when disp_flush() is called by LVGL
 */
void disp_disable_update(void)
// 暂停刷新屏幕
{
    disp_flush_enabled = false;
    // 标志置 false
}

/*Flush the content of the internal buffer the specific area on the display
 *You can use DMA or any hardware acceleration to do this operation in the background but
 *'lv_disp_flush_ready()' has to be called when finished.*/
static void disp_flush(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p)
// LVGL 刷新回调：area 是本次要刷新的矩形区域，color_p 是这块区域的像素数据
{
    if(disp_flush_enabled) {
        // 只有刷新使能时才真正写屏
        uint32_t w = area->x2 - area->x1 + 1;
        // 本次刷新区域的宽度（像素）
        uint32_t h = area->y2 - area->y1 + 1;
        // 本次刷新区域的高度（像素）
        uint32_t pixel_count = w * h;
        // 总像素数 = 宽 × 高
        
        // 直接调用批量写入函数
        LCD_WritePixels(area->x1, area->y1, area->x2, area->y2, (uint16_t *)color_p, pixel_count);
        // 调用 LCD 批量写像素：把 RGB565 数据写进 area 指定的窗口
    }
    
    lv_disp_flush_ready(disp_drv);
    // 通知 LVGL 这次刷新完成：可以继续渲染下一块（必须调用，否则 LVGL 会一直等）
}

/*OPTIONAL: GPU INTERFACE*/

/*If your MCU has hardware accelerator (GPU) then you can use it to fill a memory with a color*/
//static void gpu_fill(lv_disp_drv_t * disp_drv, lv_color_t * dest_buf, lv_coord_t dest_width,
//                    const lv_area_t * fill_area, lv_color_t color)
//{
//    /*It's an example code which should be done by your GPU*/
//    int32_t x, y;
//    dest_buf += dest_width * fill_area->y1; /*Go to the first line*/
//
//    for(y = fill_area->y1; y <= fill_area->y2; y++) {
//        for(x = fill_area->x1; x <= fill_area->x2; x++) {
//            dest_buf[x] = color;
//        }
//        dest_buf+=dest_width;    /*Go to the next line*/
//    }
//}

#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif
