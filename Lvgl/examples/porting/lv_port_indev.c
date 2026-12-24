/**
 * @file lv_port_indev_templ.c
 *
 */

/*Copy this file as "lv_port_indev.c" and set this value to "1" to enable content*/
#if 1
// 总开关：改成 0 则本文件不参与编译

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev.h"
// 本文件头文件：声明 lv_port_indev_init
#include "lvgl.h"
// LVGL 总头文件
#include "lcd.h"
// LCD 驱动：LCD_DrawBigPoint 等
#include "touch.h"
// 触摸驱动：TP_Get_Calibrated / TP_ReadX / TP_ReadY
#include "stdio.h"
// 标准输入输出（调试打印备用）
#include "usart.h"
// 串口头文件（调试打印备用）
/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void touchpad_init(void);
// 触摸屏输入设备：初始化 / 读取 / 是否按下 / 取坐标
static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);

static bool touchpad_is_pressed(void);
static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y);

static void mouse_init(void);
// 鼠标输入设备（模板自带，本工程未启用）
static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static bool mouse_is_pressed(void);
static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y);

static void keypad_init(void);
// 键盘输入设备（模板自带，本工程未启用）
static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static uint32_t keypad_get_key(void);

static void encoder_init(void);
// 编码器输入设备（模板自带，本工程未启用）
static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static void encoder_handler(void);

static void button_init(void);
// 按键输入设备（模板自带，本工程未启用）
static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static int8_t button_get_pressed_id(void);
static bool button_is_pressed(uint8_t id);

/**********************
 *  STATIC VARIABLES
 **********************/
lv_indev_t * indev_touchpad;
// 触摸屏输入设备句柄：lv_indev_drv_register 返回，本工程实际使用的就是它
lv_indev_t * indev_mouse;
// 鼠标设备句柄（未用）
lv_indev_t * indev_keypad;
// 键盘设备句柄（未用）
lv_indev_t * indev_encoder;
// 编码器设备句柄（未用）
lv_indev_t * indev_button;
// 按键设备句柄（未用）

static int32_t encoder_diff;
// 编码器增量（未用）
static lv_indev_state_t encoder_state;
// 编码器按键状态（未用）

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_indev_init(void)
// LVGL 输入设备初始化：只注册触摸屏这一种输入设备
{
    /**
     * Here you will find example implementation of input devices supported by LittelvGL:
     *  - Touchpad
     *  - Mouse (with cursor support)
     *  - Keypad (supports GUI usage only with key)
     *  - Encoder (supports GUI usage only with: left, right, push)
     *  - Button (external buttons to press points on the screen)
     *
     *  The `..._read()` function are only examples.
     *  You should shape them according to your hardware
     */

    static lv_indev_drv_t indev_drv;
    // 输入设备驱动描述结构体（静态，生命周期贯穿全程）

    /*------------------
     * Touchpad
     * -----------------*/

    /*Initialize your touchpad if you have*/
    touchpad_init();
    // 触摸初始化（本工程为空实现：TP_Init 已在 UI 任务里调用过）

    /*Register a touchpad input device*/
    lv_indev_drv_init(&indev_drv);
    // 把驱动结构体清零并填默认值
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    // 类型选 POINTER（指针/触摸类）：LVGL 据此处理点击、滑动等手势
    indev_drv.read_cb = touchpad_read;
    // 注册读取回调：LVGL 每次 lv_timer_handler 都会调它取触摸状态
    indev_touchpad = lv_indev_drv_register(&indev_drv);
    // 把输入设备注册进 LVGL，保存句柄

    /*------------------
     * Mouse
     * -----------------*/

    /*Initialize your mouse if you have*/
//    mouse_init();
// —— 下面鼠标 / 键盘 / 编码器 / 按键四类输入设备都是模板示例，已全部注释掉 ——

//    /*Register a mouse input device*/
//    lv_indev_drv_init(&indev_drv);
//    indev_drv.type = LV_INDEV_TYPE_POINTER;
//    indev_drv.read_cb = mouse_read;
//    indev_mouse = lv_indev_drv_register(&indev_drv);

    /*Set cursor. For simplicity set a HOME symbol now.*/
//    lv_obj_t * mouse_cursor = lv_img_create(lv_scr_act());
//    lv_img_set_src(mouse_cursor, LV_SYMBOL_HOME);
//    lv_indev_set_cursor(indev_mouse, mouse_cursor);

    /*------------------
     * Keypad
     * -----------------*/

    /*Initialize your keypad or keyboard if you have*/
//    keypad_init();

//    /*Register a keypad input device*/
//    lv_indev_drv_init(&indev_drv);
//    indev_drv.type = LV_INDEV_TYPE_KEYPAD;
//    indev_drv.read_cb = keypad_read;
//    indev_keypad = lv_indev_drv_register(&indev_drv);

    /*Later you should create group(s) with `lv_group_t * group = lv_group_create()`,
     *add objects to the group with `lv_group_add_obj(group, obj)`
     *and assign this input device to group to navigate in it:
     *`lv_indev_set_group(indev_keypad, group);`*/

    /*------------------
     * Encoder
     * -----------------*/

    /*Initialize your encoder if you have*/
//    encoder_init();

//    /*Register a encoder input device*/
//    lv_indev_drv_init(&indev_drv);
//    indev_drv.type = LV_INDEV_TYPE_ENCODER;
//    indev_drv.read_cb = encoder_read;
//    indev_encoder = lv_indev_drv_register(&indev_drv);

    /*Later you should create group(s) with `lv_group_t * group = lv_group_create()`,
     *add objects to the group with `lv_group_add_obj(group, obj)`
     *and assign this input device to group to navigate in it:
     *`lv_indev_set_group(indev_encoder, group);`*/

    /*------------------
     * Button
     * -----------------*/

    /*Initialize your button if you have*/
//    button_init();

//    /*Register a button input device*/
//    lv_indev_drv_init(&indev_drv);
//    indev_drv.type = LV_INDEV_TYPE_BUTTON;
//    indev_drv.read_cb = button_read;
//    indev_button = lv_indev_drv_register(&indev_drv);

    /*Assign buttons to points on the screen*/
//    static const lv_point_t btn_points[2] = {
//        {10, 10},   /*Button 0 -> x:10; y:10*/
//        {40, 100},  /*Button 1 -> x:40; y:100*/
//    };
//    lv_indev_set_button_points(indev_button, btn_points);
// 本工程只保留触摸屏输入，其余输入设备不注册
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/*------------------
 * Touchpad
 * -----------------*/

/*Initialize your touchpad*/
static void touchpad_init(void)
// 触摸初始化（空实现）
{
    /*Your code comes here*/
}


extern  uint16_t pressure;
/*Will be called by the library to read the touchpad*/
static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
// LVGL 读取触摸状态的入口：把当前触摸坐标和按下/松开状态填进 data
{
    static uint16_t last_x = 0;
    // 上一次有效的 X 坐标：松手后 LVGL 仍需要坐标（用于判断在哪个控件上松手）
    static uint16_t last_y = 0;
    // 上一次有效的 Y 坐标
    uint16_t x, y;
    // 本次读到的坐标
    
    int ret = TP_Get_Calibrated(&x, &y);
    // 读触摸坐标并换算成屏幕像素：返回 1=按下，0=未按
    
    // 调试打印（仅在需要时取消注释）
    // char buf[64];
    // sprintf(buf, "ret=%d x=%d y=%d\r\n", ret, x, y);
    // HAL_UART_Transmit(&huart2, (uint8_t*)buf, strlen(buf), 100);
    
    if (ret) {
        // 读到了有效触摸：坐标用新值，状态=按下
        data->point.x = x;
        // X 坐标
        data->point.y = y;
        // Y 坐标
        data->state = LV_INDEV_STATE_PR;
        // 状态：按下
        last_x = x;
        // 记住这次 X 坐标
        last_y = y;
        // 记住这次 Y 坐标
    } else {
        // 没触摸：坐标沿用上一次的值，状态=松开
        data->point.x = last_x;
        // X 坐标用上一次的值
        data->point.y = last_y;
        // Y 坐标用上一次的值
        data->state = LV_INDEV_STATE_REL;
        // 状态：松开
    }
}

/*Return true is the touchpad is pressed*/
static bool touchpad_is_pressed(void)
// 触摸是否按下（模板函数，本工程未使用）
{
    /*Your code comes here*/

	return 1;
	// 固定返回 1（占位）
}

/*Get the x and y coordinates if the touchpad is pressed*/
static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y)
// 读原始触摸坐标并画点（模板函数，本工程未使用）
{
    /*Your code comes here*/

    (*x) = TP_ReadX();
    // 读 X 原始 AD 值
    (*y) = TP_ReadY();
    // 读 Y 原始 AD 值
	LCD_DrawBigPoint(*x, *y, 0xFFE0);  
	// 在屏幕上画一个粗点（调试用）
}

/*------------------
 * Mouse
 * -----------------*/

/*Initialize your mouse*/
static void mouse_init(void)
// 鼠标初始化（空，未启用）
{
    /*Your code comes here*/
}

/*Will be called by the library to read the mouse*/
static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
// 鼠标读取回调（未启用）
{
    /*Get the current x and y coordinates*/
    mouse_get_xy(&data->point.x, &data->point.y);
    // 取鼠标坐标

    /*Get whether the mouse button is pressed or released*/
    if(mouse_is_pressed()) {
        data->state = LV_INDEV_STATE_PR;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }
}

/*Return true is the mouse button is pressed*/
static bool mouse_is_pressed(void)
{
    /*Your code comes here*/

    return false;
    // 鼠标是否按下（固定 false）
}

/*Get the x and y coordinates if the mouse is pressed*/
static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y)
{
    /*Your code comes here*/

    (*x) = 0;
    // 鼠标坐标（固定 0,0）
    (*y) = 0;
}

/*------------------
 * Keypad
 * -----------------*/

/*Initialize your keypad*/
static void keypad_init(void)
{
    /*Your code comes here*/
    // 键盘初始化（空，未启用）
}

/*Will be called by the library to read the mouse*/
static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
// 键盘读取回调（未启用）
{
    static uint32_t last_key = 0;

    /*Get the current x and y coordinates*/
    mouse_get_xy(&data->point.x, &data->point.y);
    // 键盘模式下的坐标（未用）

    /*Get whether the a key is pressed and save the pressed key*/
    uint32_t act_key = keypad_get_key();
    // 读当前按下的键
    if(act_key != 0) {
        data->state = LV_INDEV_STATE_PR;

        /*Translate the keys to LVGL control characters according to your key definitions*/
        switch(act_key) {
            case 1:
                act_key = LV_KEY_NEXT;
                break;
            case 2:
                act_key = LV_KEY_PREV;
                break;
            case 3:
                act_key = LV_KEY_LEFT;
                break;
            case 4:
                act_key = LV_KEY_RIGHT;
                break;
            case 5:
                act_key = LV_KEY_ENTER;
                break;
        }

        last_key = act_key;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->key = last_key;
}

/*Get the currently being pressed key.  0 if no key is pressed*/
static uint32_t keypad_get_key(void)
{
    /*Your code comes here*/

    return 0;
    // 读按键值（固定 0，未启用）
}

/*------------------
 * Encoder
 * -----------------*/

/*Initialize your keypad*/
static void encoder_init(void)
{
    /*Your code comes here*/
    // 编码器初始化（空，未启用）
}

/*Will be called by the library to read the encoder*/
static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{

    data->enc_diff = encoder_diff;
    // 编码器读取回调：把增量和按键状态交给 LVGL
    data->state = encoder_state;
}

/*Call this function in an interrupt to process encoder events (turn, press)*/
static void encoder_handler(void)
{
    /*Your code comes here*/

    encoder_diff += 0;
    // 编码器事件处理（占位）
    encoder_state = LV_INDEV_STATE_REL;
}

/*------------------
 * Button
 * -----------------*/

/*Initialize your buttons*/
static void button_init(void)
{
    /*Your code comes here*/
    // 按键初始化（空，未启用）
}

/*Will be called by the library to read the button*/
static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{

    static uint8_t last_btn = 0;
    // 按键读取回调（未启用）

    /*Get the pressed button's ID*/
    int8_t btn_act = button_get_pressed_id();

    if(btn_act >= 0) {
        data->state = LV_INDEV_STATE_PR;
        last_btn = btn_act;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    /*Save the last pressed button's ID*/
    data->btn_id = last_btn;
    // 把按键 ID 交给 LVGL
}

/*Get ID  (0, 1, 2 ..) of the pressed button*/
static int8_t button_get_pressed_id(void)
{
    uint8_t i;

    /*Check to buttons see which is being pressed (assume there are 2 buttons)*/
    for(i = 0; i < 2; i++) {
        // 遍历 2 个按键，看哪个被按下
        /*Return the pressed button's ID*/
        if(button_is_pressed(i)) {
            return i;
        }
    }

    /*No button pressed*/
    return -1;
}

/*Test if `id` button is pressed or not*/
static bool button_is_pressed(uint8_t id)
{

    /*Your code comes here*/

    return false;
    // 按键是否按下（固定 false）
}

#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif
