#include "pal.h"
#include "Taskhandel.h"
#include "lvgl.h"
// LVGL 总头文件：控件、样式、事件 API
#include "flash.h" 
// Flash 上层：Log_Obj / Log_ReadOne / LOG_OBJ_SIZE
#include "stdio.h"
// 标准输入输出：snprintf
#include "stm32f4xx.h"
// STM32F4 寄存器定义（HAL_GPIO_WritePin / xTaskGetTickCount 等声明来自这里与 FreeRTOS）
// 字体声明
extern lv_font_t font_chinese_9;
// 中文字库：24px 字号（font_chinese_9.c 里定义），所有中文文本都用它


lv_obj_t *bar_light;
// 光照数值标签（全局：page_main_update_data 里要更新它）
lv_obj_t *label_light;
// 光照数值标签句柄

lv_obj_t *page_main_create(void);
// 创建主监控页面，返回根对象
void page_log_refresh(void);
// 刷新日志页列表
/* 全局控件 */
static lv_obj_t *label_temp;
// 温度数值标签
static lv_obj_t *label_humi;
// 湿度数值标签
static lv_obj_t *label_status;
// 底部状态栏：在线/离线
static lv_obj_t *label_uptime;
// 底部状态栏：运行时长
static lv_obj_t *bar_temp;
// 温度进度条
static lv_obj_t *bar_humi;
// 湿度进度条
static lv_obj_t *btn_test;  // 按钮句柄
// 右上角“日志”按钮

//=====新增日志页面全局控件=====
static lv_obj_t *scr_log = NULL;    //日志屏幕
// 日志页屏幕对象：第一次点“日志”按钮时才创建
static lv_obj_t *list_log = NULL;   //日志列表
// 日志页里的列表控件
static lv_obj_t *btn_back;         //日志页返回按钮
// 日志页左上角“返回”按钮
//static lv_obj_t *scr_main = NULL;    //日志屏幕

extern lv_obj_t *main_scr;
// 主界面根对象（定义在 Taskhandel.c）
static void btn_back_click(lv_event_t *e);
// 日志页返回按钮回调（私有）
void page_main_update_status(uint8_t connected);
// 更新底部在线/离线状态
extern volatile uint32_t log_write_offset;
// 日志区当前写指针：日志页从这里往前倒序读

lv_obj_t *page_log_create(void)
// 创建日志页屏幕：返回按钮 + 标题 + 可滚动日志列表
{
    lv_obj_t *scr = lv_obj_create(NULL);				//NULL 创建独立屏幕
    // 创建独立屏幕（不依附默认屏幕）
    lv_obj_set_style_bg_color(scr,lv_color_hex(0xF8F9FA),0);
    // 屏幕背景色：浅灰 0xF8F9FA
    lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);			//禁用 scr 这个 LVGL 屏幕对象的滚动功能
    // 禁止整屏滚动：只让里面的列表滚动

    //顶部返回按钮
    btn_back = lv_btn_create(scr);
    // 创建“返回”按钮
    lv_obj_set_size(btn_back,65,35);
    // 按钮尺寸 65x35
    lv_obj_align(btn_back,LV_ALIGN_TOP_LEFT,5,5);
    // 定位到左上角，留 5px 边距
    lv_obj_set_style_bg_color(btn_back,lv_color_hex(0x0F3460),0);
    // 按钮底色：深蓝 0x0F3460
	
    lv_obj_t *lab_back = lv_label_create(btn_back);
    // 按钮上的文字标签
    lv_label_set_text(lab_back,"返回");
    // 文字：返回
		lv_obj_align(lab_back, LV_ALIGN_CENTER, 0, 0); 
		// 文字在按钮内居中
    lv_obj_set_style_text_font(lab_back,&font_chinese_9,0);
    // 使用中文字库
    lv_obj_add_event_cb(btn_back,btn_back_click,LV_EVENT_CLICKED,NULL);	//事件回调
    // 绑定点击事件：点返回就切回主界面

    //页面标题
    lv_obj_t *title_log = lv_label_create(scr);
    // 页面标题标签
    lv_label_set_text(title_log,"系统运行日志");
    // 标题文字：系统运行日志
    lv_obj_align(title_log,LV_ALIGN_TOP_MID,0,8);
    // 顶部居中，下移 8px
    lv_obj_set_style_text_font(title_log,&font_chinese_9,0);
    // 使用中文字库

    //日志列表（可滚动）
    list_log = lv_list_create(scr);
    // 创建列表控件：每条日志是一行文本
    lv_obj_set_size(list_log,lv_obj_get_width(scr)-10,lv_obj_get_height(scr)-60);
    // 列表宽 = 屏宽-10，高 = 屏高-60（留出标题和边距）
    lv_obj_align(list_log,LV_ALIGN_BOTTOM_MID,0,-5);
    // 列表贴底部居中，下移 -5
    lv_obj_set_style_radius(list_log,6,0);
    // 列表圆角 6px

    return scr;
    // 返回日志页屏幕对象
}

//日志按钮事件回调
static void btn_click_jump_log(lv_event_t *e)
// 主界面右上角“日志”按钮的回调：跳到日志页
{
    if(scr_log == NULL)
    // 日志页还没创建过就先创建（懒加载，省内存）
        scr_log = page_log_create();
    lv_scr_load(scr_log);			//加载日志页面
    // 切换到日志页
    page_log_refresh(); //仅切页面刷新1次日志
    // 切过来时刷新一次日志列表（显示最新日志）
}

//日志页【返回】按钮回调
static void btn_back_click(lv_event_t *e)
// 日志页“返回”按钮回调：切回主界面
{

	lv_scr_load(main_scr);
	// 加载主界面
	 page_main_update_status(g_mqtt_connected);				//返回主页面后更新连接状态
	 // 回到主界面后同步一次在线/离线状态显示
}


/**
 * @brief  创建主监控页面
 * @retval 返回页面根对象
 */
lv_obj_t *page_main_create(void)
// 创建主监控页面：顶部标题 + 三张卡片（温度/光照/湿度）+ 底部状态栏 + 日志按钮
{
    // 创建独立屏幕对象，NULL 表示不依附默认屏幕
    lv_obj_t *scr = lv_obj_create(NULL);			
    // 创建独立屏幕对象

    // 设置屏幕背景色：浅灰蓝
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xE8EEF5), 0);
    // 屏幕背景色：浅灰蓝 0xE8EEF5
    // 禁用屏幕整体滑动功能
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);							
    // 禁止屏幕整体滚动
    // 关闭滚动条显示
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);				 
    // 关闭滚动条显示

    // ===================== 顶部主标题 =====================
    lv_obj_t *title = lv_label_create(scr);                 // 创建文本标签
    // 顶部主标题标签
    lv_label_set_text(title, "边缘网关监控");               // 设置标题文字
    // 标题文字：边缘网关监控
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 4);            // 顶部居中，Y偏移4
    // 顶部居中，Y 偏移 4px
    lv_obj_set_style_text_color(title, lv_color_hex(0x2D3748), 0); // 文字深灰
    // 文字颜色：深灰 0x2D3748
    lv_obj_set_style_text_font(title, &font_chinese_9, 0);   // 设置中文字体
    // 使用中文字库

    // 定义三张卡片宽度、高度，320屏无缝均分
    const int card_w1 = 106;
    // 温度卡片宽度 106
    const int card_w2 = 106;
    // 光照卡片宽度 106
    const int card_w3 = 108;
    // 湿度卡片宽度 108（三张加起来 320，正好铺满）
    const int card_h = 90;
    // 卡片高度 90

    // 计算卡片组水平居中偏移量
    int group_x = (320 - (card_w1 + card_w2 + card_w3)) / 2;
    // 卡片组水平居中偏移量：(320 - 320)/2 = 0
    // 卡片Y坐标：底部状态栏(32高)上方，预留间距
    int base_y = 240 - 32 - card_h - 42;
    // 卡片 Y 坐标：240 - 状态栏32 - 卡片高90 - 42 = 76

    // ===================== 左侧 温度卡片 =====================
    lv_obj_t *card_temp = lv_obj_create(scr);               // 创建卡片容器
    // 创建温度卡片容器
    lv_obj_set_size(card_temp, card_w1, card_h);            // 设置卡片尺寸
    // 设置卡片尺寸
    lv_obj_align(card_temp, LV_ALIGN_TOP_LEFT, group_x, base_y); // 定位卡片
    // 定位到左上角，X=group_x, Y=base_y
    lv_obj_clear_flag(card_temp, LV_OBJ_FLAG_SCROLLABLE);   // 禁止卡片内部滑动
    // 禁止卡片内部滚动
    lv_obj_set_style_bg_color(card_temp, lv_color_hex(0xFFFFFF), 0); // 卡片白底
    // 卡片白底
    lv_obj_set_style_border_width(card_temp, 1, 0);         // 边框宽度1px
    // 边框宽度 1px
    lv_obj_set_style_border_color(card_temp, lv_color_hex(0xC9D8E8), 0); // 边框浅灰
    // 边框颜色浅灰蓝 0xC9D8E8
    lv_obj_set_style_radius(card_temp, 0, 0);               // 直角卡片
    // 直角卡片（圆角 0）

    // 卡片顶部标签：温度
    lv_obj_t *icon_temp = lv_label_create(card_temp);
    // 卡片顶部“温度”标签
    lv_label_set_text(icon_temp, "温度");
    // 文字：温度
    lv_obj_align(icon_temp, LV_ALIGN_TOP_MID, 0, 4);         // 靠近卡片顶部
    // 顶部居中，Y 偏移 4
    lv_obj_set_style_text_color(icon_temp, lv_color_hex(0xE53E3E), 0); // 红色文字
    // 文字红色 0xE53E3E
    lv_obj_set_style_text_font(icon_temp, &font_chinese_9, 0);
    // 使用中文字库

    // 温度数值显示标签
    label_temp = lv_label_create(card_temp);
    // 温度数值标签（全局，供更新函数使用）
    lv_label_set_text(label_temp, "--.-C");
    // 初始占位文字 --.-C
    lv_obj_align(label_temp, LV_ALIGN_TOP_MID, 0, 32);
    // 顶部居中，Y 偏移 32
    lv_obj_set_style_text_color(label_temp, lv_color_hex(0xE53E3E), 0);
    // 数值颜色与标题一致：红色
    lv_obj_set_style_text_font(label_temp, &font_chinese_9, 0);
    // 使用中文字库

    // 温度进度条
    bar_temp = lv_bar_create(card_temp);
    // 温度进度条
    lv_obj_set_size(bar_temp, 85, 8);                       // 进度条尺寸
    // 进度条尺寸 85x8
    lv_obj_align(bar_temp, LV_ALIGN_BOTTOM_MID, 0, 0);      // 紧贴卡片底部
    // 贴卡片底部居中
    lv_bar_set_range(bar_temp, -10, 60);                    // 进度条量程
    // 量程 -10~60℃
    lv_bar_set_value(bar_temp, 0, LV_ANIM_ON);              // 初始值0，开启动画
    // 初始值 0，带动画
    lv_obj_set_style_bg_color(bar_temp, lv_color_hex(0xE2E8F0), LV_PART_MAIN); // 轨道底色
    // 轨道底色：浅灰 0xE2E8F0
    lv_obj_set_style_bg_color(bar_temp, lv_color_hex(0xE53E3E), LV_PART_INDICATOR); // 进度色
    // 进度色：红色
    lv_obj_set_style_radius(bar_temp, 2, 0);                // 进度条圆角
    // 进度条圆角 2px

    // ===================== 中间 光照卡片 =====================
    lv_obj_t *card_light = lv_obj_create(scr);
    // 创建光照卡片容器
    lv_obj_set_size(card_light, card_w2, card_h);
    // 设置卡片尺寸
    lv_obj_align(card_light, LV_ALIGN_TOP_LEFT, group_x + card_w1, base_y);
    // 定位：紧挨温度卡片右侧
    lv_obj_clear_flag(card_light, LV_OBJ_FLAG_SCROLLABLE);
    // 禁止卡片内部滚动
    lv_obj_set_style_bg_color(card_light, lv_color_hex(0xFFFFFF), 0);
    // 卡片白底
    lv_obj_set_style_border_width(card_light, 1, 0);
    // 边框宽度 1px
    lv_obj_set_style_border_color(card_light, lv_color_hex(0xC9D8E8), 0);
    // 边框颜色浅灰蓝
    lv_obj_set_style_radius(card_light, 0, 0);
    // 直角卡片

    // 卡片顶部标签：光照
    lv_obj_t *icon_light = lv_label_create(card_light);
    // 卡片顶部“光照”标签
    lv_label_set_text(icon_light, "光照");
    // 文字：光照
    lv_obj_align(icon_light, LV_ALIGN_TOP_MID, 0, 4);
    // 顶部居中，Y 偏移 4
    lv_obj_set_style_text_color(icon_light, lv_color_hex(0xD69E00), 0); // 黄色文字
    // 文字黄色 0xD69E00
    lv_obj_set_style_text_font(icon_light, &font_chinese_9, 0);
    // 使用中文字库

    // 光照数值显示标签
    label_light = lv_label_create(card_light);
    // 光照数值标签（全局）
    lv_label_set_text(label_light, "----");
    // 初始占位文字 ----
    lv_obj_align(label_light, LV_ALIGN_TOP_MID, 0, 32);
    // 顶部居中，Y 偏移 32
    lv_obj_set_style_text_color(label_light, lv_color_hex(0xD69E00), 0);
    // 数值颜色：黄色
    lv_obj_set_style_text_font(label_light, &font_chinese_9, 0);
    // 使用中文字库

    // 光照进度条
    bar_light = lv_bar_create(card_light);
    // 光照进度条（全局）
    lv_obj_set_size(bar_light, 85, 8);
    // 进度条尺寸 85x8
    lv_obj_align(bar_light, LV_ALIGN_BOTTOM_MID, 0, 0);      // 紧贴卡片底部
    // 贴卡片底部居中
    lv_bar_set_range(bar_light, 0, 20000);                  // 光照量程 0~20000
    // 量程 0~20000 lux
    lv_bar_set_value(bar_light, 0, LV_ANIM_ON);
    // 初始值 0，带动画
    lv_obj_set_style_bg_color(bar_light, lv_color_hex(0xE2E8F0), LV_PART_MAIN);
    // 轨道底色浅灰
    lv_obj_set_style_bg_color(bar_light, lv_color_hex(0xD69E00), LV_PART_INDICATOR);
    // 进度色：黄色
    lv_obj_set_style_radius(bar_light, 2, 0);
    // 进度条圆角 2px

    // ===================== 右侧 湿度卡片 =====================
    lv_obj_t *card_humi = lv_obj_create(scr);
    // 创建湿度卡片容器
    lv_obj_set_size(card_humi, card_w3, card_h);
    // 设置卡片尺寸
    lv_obj_align(card_humi, LV_ALIGN_TOP_LEFT, group_x + card_w1 + card_w2, base_y);
    // 定位：紧挨光照卡片右侧
    lv_obj_clear_flag(card_humi, LV_OBJ_FLAG_SCROLLABLE);
    // 禁止卡片内部滚动
    lv_obj_set_style_bg_color(card_humi, lv_color_hex(0xFFFFFF), 0);
    // 卡片白底
    lv_obj_set_style_border_width(card_humi, 1, 0);
    // 边框宽度 1px
    lv_obj_set_style_border_color(card_humi, lv_color_hex(0xC9D8E8), 0);
    // 边框颜色浅灰蓝
    lv_obj_set_style_radius(card_humi, 0, 0);
    // 直角卡片

    // 卡片顶部标签：湿度
    lv_obj_t *icon_humi = lv_label_create(card_humi);
    // 卡片顶部“湿度”标签
    lv_label_set_text(icon_humi, "湿度");
    // 文字：湿度
    lv_obj_align(icon_humi, LV_ALIGN_TOP_MID, 0, 4);
    // 顶部居中，Y 偏移 4
    lv_obj_set_style_text_color(icon_humi, lv_color_hex(0x319795), 0); // 青绿色文字
    // 文字青绿色 0x319795
    lv_obj_set_style_text_font(icon_humi, &font_chinese_9, 0);
    // 使用中文字库

    // 湿度数值显示标签
    label_humi = lv_label_create(card_humi);
    // 湿度数值标签
    lv_label_set_text(label_humi, "--.-%");
    // 初始占位文字 --.-%
    lv_obj_align(label_humi, LV_ALIGN_TOP_MID, 0, 32);
    // 顶部居中，Y 偏移 32
    lv_obj_set_style_text_color(label_humi, lv_color_hex(0x319795), 0);
    // 数值颜色：青绿色
    lv_obj_set_style_text_font(label_humi, &font_chinese_9, 0);
    // 使用中文字库

    // 湿度进度条
    bar_humi = lv_bar_create(card_humi);
    // 湿度进度条
    lv_obj_set_size(bar_humi, 85, 8);
    // 进度条尺寸 85x8
    lv_obj_align(bar_humi, LV_ALIGN_BOTTOM_MID, 0, 0);      // 紧贴卡片底部
    // 贴卡片底部居中
    lv_bar_set_range(bar_humi, 0, 100);                    // 湿度量程 0~100%
    // 量程 0~100%
    lv_bar_set_value(bar_humi, 0, LV_ANIM_ON);
    // 初始值 0，带动画
    lv_obj_set_style_bg_color(bar_humi, lv_color_hex(0xE2E8F0), LV_PART_MAIN);
    // 轨道底色浅灰
    lv_obj_set_style_bg_color(bar_humi, lv_color_hex(0x319795), LV_PART_INDICATOR);
    // 进度色：青绿色
    lv_obj_set_style_radius(bar_humi, 2, 0);
    // 进度条圆角 2px

    // ===================== 底部状态栏 =====================
    lv_obj_t *footer = lv_obj_create(scr);
    // 底部状态栏容器
    lv_obj_set_width(footer, lv_obj_get_width(scr));         // 宽度铺满整屏
    // 宽度铺满整屏（320）
    lv_obj_set_height(footer, 32);                          // 状态栏高度32
    // 高度 32
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);        // 贴屏幕底部
    // 贴屏幕底部居中
    lv_obj_set_style_bg_color(footer, lv_color_hex(0x121A2C), 0); // 深色背景
    // 深色背景 0x121A2C
    lv_obj_set_style_radius(footer, 0, 0);
    // 直角
    lv_obj_set_style_border_width(footer, 1, 0);
    // 边框宽度 1px
    lv_obj_set_style_border_color(footer, lv_color_hex(0x121A2C), 0);
    // 边框颜色与背景同色（等于无边框）
    lv_obj_clear_flag(footer, LV_OBJ_FLAG_SCROLLABLE);       // 禁止状态栏滑动
    // 禁止状态栏滚动
    lv_obj_set_scrollbar_mode(footer, LV_SCROLLBAR_MODE_OFF);			//关闭滑动条
    // 关闭状态栏滚动条

    // 左侧：连接状态提示
    label_status = lv_label_create(footer);
    // 左侧：连接状态标签
    lv_label_set_text(label_status, "● 等待连接...");
    // 初始文字：● 等待连接...
    lv_obj_align(label_status, LV_ALIGN_LEFT_MID, 6, 0);
    // 靠左垂直居中，左偏移 6
    lv_obj_set_style_text_color(label_status, lv_color_hex(0xE2E8F0), 0);
    // 文字颜色浅灰 0xE2E8F0
    lv_obj_set_style_text_font(label_status, &font_chinese_9, 0);
    // 使用中文字库

    // 右侧：系统运行时长
    label_uptime = lv_label_create(footer);
    // 右侧：运行时长标签
    lv_label_set_text(label_uptime, "运行 00:00:00");
    // 初始文字：运行 00:00:00
    lv_obj_align(label_uptime, LV_ALIGN_RIGHT_MID, -6, 0);
    // 靠右垂直居中，右偏移 -6
    lv_obj_set_style_text_color(label_uptime, lv_color_hex(0xC9D8E8), 0);
    // 文字颜色浅蓝灰 0xC9D8E8
    lv_obj_set_style_text_font(label_uptime, &font_chinese_9, 0);
    // 使用中文字库

    // ===================== 右上角 日志按钮 =====================
    btn_test = lv_btn_create(scr);                          // 创建按键
    // 右上角“日志”按钮
    lv_obj_set_size(btn_test, 65, 35);                      // 按键尺寸
    // 按钮尺寸 65x35
    lv_obj_align(btn_test, LV_ALIGN_TOP_RIGHT, -3, 3);      // 屏幕右上角
    // 定位到右上角，边距 3
    lv_obj_set_style_bg_color(btn_test, lv_color_hex(0x4A90E2), 0); // 蓝色按键
    // 按钮蓝色 0x4A90E2
    lv_obj_set_style_radius(btn_test, 4, 0);                // 按键圆角
    // 按钮圆角 4px

    // 按钮文字
    lv_obj_t *lab_btn = lv_label_create(btn_test);
    // 按钮上的文字标签
    lv_label_set_text(lab_btn, "日志");
    // 文字：日志
		lv_obj_align(lab_btn, LV_ALIGN_CENTER, 0, 0); 
		// 文字在按钮内居中
    lv_obj_set_style_text_color(lab_btn, lv_color_white(), 0);
    // 文字白色
    lv_obj_set_style_text_font(lab_btn, &font_chinese_9, 0);
    // 使用中文字库

    // 绑定点击事件回调函数
    lv_obj_add_event_cb(btn_test, btn_click_jump_log, LV_EVENT_CLICKED, NULL);
    // 绑定点击事件：点“日志”跳到日志页

    // 返回当前页面句柄
    return scr;
    // 返回主界面根对象，供 lv_scr_load 加载
}
/*
事件触发→Log_Write→打包Log_Obj→W25Q存入→log_write_offset++
                                  ↓
点击日志按钮→page_log_refresh→从log_write_offset倒序向前读→渲染列表(新在上)

从 ** 日志尾部（即将写入的空白地址）** 往前一条一条读；
读到有效日志立刻加到列表，先读到的最新日志排在最上面；
最多 30 条，旧日志不会被擦除，但超出条数不再显示；
每次打开日志页清空列表，重新倒序刷新。
*/
//刷新日志列表，从flash读取日志      效果：新日志置顶，老日志自动不在列表展示，不用每次全擦分区。
void page_log_refresh(void)
// 刷新日志页：从日志区末尾往前倒序读，最多显示 30 条（新的在最上面）
{
    if(list_log == NULL) return;
    // 列表控件还没创建（日志页没打开过）：直接返回
    lv_obj_clean(list_log);		//清空列表原有所有条目
    // 清空列表里已有的条目，重新渲染

    Log_Obj log_tmp;
    // 临时存放读出的日志
	uint32_t offset = log_write_offset;		//下一条要写入的空白地址，最后一条有效日志在它前面(日志写指针 为空白地址)
	// offset 从日志写指针开始：它指向“下一条要写的空白地址”，最后一条有效日志在它前面
    char buf[128];
    // 拼显示文本的缓冲区：时间 + 等级 + 内容
    const char *level_str;
    // 等级字符串指针
    uint8_t cnt=0;		//计数，最多只显示 30 条日志
    // 已显示的条数，最多 30 条

    // 倒着往前读，最多30条
    while(offset >= LOG_OBJ_SIZE && cnt<30)
    // 倒着往前读：offset 至少还能减一条，且没超过 30 条
    {
        offset -= LOG_OBJ_SIZE;					//地址先往前挪一条日志长度，指向当前最后一条有效日志的起始地址
        // 先往前挪一条日志的长度，指向最后一条有效日志的起始地址
        if(Log_ReadOne(offset,&log_tmp) == 0)
        // 读这一条：成功（返回 0）才显示
        {
            uint32_t sec = log_tmp.time_stamp / 1000U;
            // 时间戳是毫秒 tick，换算成秒
            uint32_t h = sec / 3600U;
            // 小时 = 秒 / 3600
            uint32_t m = (sec % 3600U) / 60U;
            // 分钟 = (秒 % 3600) / 60
            uint32_t s = sec % 60U;
            // 秒 = 秒 % 60

            switch(log_tmp.level)
            // 按日志等级转成字符串
            {
                case LOG_INFO:  level_str="INFO";break;
                case LOG_WARN:  level_str="WARN";break;
                case LOG_ERROR: level_str="ERROR";break;
                default:level_str="UNK";break;
                // 未知等级显示 UNK
            }
            snprintf(buf,sizeof(buf),"%02u:%02u:%02u %s %s",(unsigned)h,(unsigned)m,(unsigned)s,level_str,log_tmp.content);
            // 拼一行：HH:MM:SS 等级 内容（用 %02u 保证两位补零）
            lv_obj_t *item = lv_list_add_text(list_log,buf);
            // 往列表里加一行文本，返回该行对象
            (void)item;
            // 显式丢弃未用变量，避免编译警告
           // lv_obj_set_style_text_font(item,&font_chinese_9,0);
            cnt++;
            // 已显示条数加一
        }
    }
}


extern TickType_t idle_tick;
extern uint8_t lcd_bl_en ; //1亮屏 0熄屏
// 更新函数
void page_main_update_data(float temp, float humi, float light, uint8_t valid)
{
    /* Labels are created again when returning from the log page. */
    static float temp_last = -999.0f;
    static float humi_last = -999.0f;
    static float light_last = -99999.0f;
    bool wake = false;
    if (valid & SAMPLE_TEMP_HUMIDITY) {
        lv_label_set_text_fmt(label_temp, "%.1fC", temp);
        lv_label_set_text_fmt(label_humi, "%.1f%%", humi);
        lv_bar_set_value(bar_temp, (int)temp, LV_ANIM_ON);
        lv_bar_set_value(bar_humi, (int)humi, LV_ANIM_ON);
        wake = temp - temp_last > 3 || temp_last - temp > 3 ||
               humi - humi_last > 3 || humi_last - humi > 3;
        temp_last = temp;
        humi_last = humi;
    }
    if (valid & SAMPLE_LIGHT) {
        lv_label_set_text_fmt(label_light, "%.0fL", light);
        lv_bar_set_value(bar_light, (int)light, LV_ANIM_ON);
        wake = wake || light - light_last > 10 || light_last - light > 10;
        light_last = light;
    }
    if (wake) {
        idle_tick = xTaskGetTickCount();
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
        lcd_bl_en = 1;
    }
}

// 更新连接状态
void page_main_update_status(uint8_t connected)
// 更新底部状态栏的在线/离线显示
{
	if(!label_status) return;																									//创建成功为1 label_status 底部部件文本
	// 状态标签还没创建：直接返回
    if(connected)
    // 已连接
    {
        lv_label_set_text(label_status, "在线");
        // 文字改为“在线”
        lv_obj_set_style_text_color(label_status, lv_color_hex(0x4ECDC4), 0);
        // 颜色改为青绿 0x4ECDC4
    }
    else
    {
        const char *status = "离线";
        switch (mqtt_link_status) {
            case MQTT_LINK_CONFIG: status = "离线:CFG"; break;
            case MQTT_LINK_ESP_AT: status = "离线:AT"; break;
            case MQTT_LINK_WIFI: status = "离线:WiFi"; break;
            case MQTT_LINK_TCP: status = "离线:TCP"; break;
            case MQTT_LINK_BROKER: status = "离线:MQTT"; break;
            default: break;
        }
        lv_label_set_text(label_status, status);
        // 未连接：文字改为“离线”
        lv_obj_set_style_text_color(label_status, lv_color_hex(0xFF6B6B), 0);
        // 颜色改为红色 0xFF6B6B
    }
}

// 更新运行时间
void page_main_update_uptime(uint32_t seconds)
// 更新底部状态栏的运行时长显示
{
    if(!label_uptime) return;
    // 时长标签还没创建：直接返回
    uint32_t h = seconds / 3600;
    // 小时 = 秒 / 3600
    uint32_t m = (seconds % 3600) / 60;
    // 分钟 = (秒 % 3600) / 60
    uint32_t s = seconds % 60;
    // 秒 = 秒 % 60
    lv_label_set_text_fmt(label_uptime, "运行 %02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);
    // 格式化：运行 HH:MM:SS（%02u 两位补零）
}


