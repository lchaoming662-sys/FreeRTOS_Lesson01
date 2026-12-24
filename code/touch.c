#include "spi.h"
// SPI 头文件：拿到 hspi1 句柄
#include "touch.h"
// 触摸头文件：TP_CS 等引脚宏、LCD_W/LCD_H、函数声明
#include "stdio.h"
// stdio：调试打印用（原工程的调试打印已删）
#include "usart.h"
// 串口头文件（原工程用来往 USART2 打调试信息，已不使用）
#include "string.h"
// 字符串处理
#include "FreeRTOS.h"
// FreeRTOS 基础定义
#include "task.h"
// FreeRTOS 任务 API：xTaskGetTickCount
extern SPI_HandleTypeDef hspi1;  // 已改 SPI1
// SPI1 句柄：触摸和 LCD 共用（XPT2046 也在 SPI1 上）
extern TickType_t idle_tick;
// UI 任务里的空闲计时起点：触摸按下要重置它（防止息屏）
extern uint8_t lcd_bl_en;
// 背光状态标志：触摸按下要把它置 1

 uint16_t pressure;
 // 触摸压力值：全局变量，调试时可在 Watch 窗口观察
 

 
static uint8_t TP_ReadWrite(uint8_t data)
// 私有函数：SPI1 全双工交换 1 个字节（发一个同时收一个）
{
    uint8_t rx;
    // 发送 data 并同时接收 rx（XPT2046 是 SPI 从机，读数据靠发 0xFF 换回）
    HAL_SPI_TransmitReceive(&hspi1, &data, &rx, 1, 100);
    return rx;
}

static uint16_t TP_Read_AD(uint8_t cmd)
// 私有函数：读 XPT2046 的 12 位 AD 值
{
    uint16_t temp = 0;
	LCD_CS_SET;
	// 先取消 LCD 片选，避免两个从机同时被选中
    TP_CS_CLR;
    // 选中触摸芯片
    TP_ReadWrite(cmd);
    // 发送命令字节（选择要读的通道）
    temp = TP_ReadWrite(0xFF) << 8;
    // 读高 8 位
    temp |= TP_ReadWrite(0xFF);
    // 读低 8 位并拼起来
    TP_CS_SET;
    // 取消触摸片选
    temp >>= 4;
    // XPT2046 返回 16 位里高 12 位有效，右移 4 位得到 0~4095 的 AD 值
    return temp;
}

uint16_t TP_ReadX(void)
// 读 X 通道原始值：命令 0xD0（单端、X 正、12 位）
{
    return TP_Read_AD(0xD0);
}

uint16_t TP_ReadY(void)
// 读 Y 通道原始值：命令 0x90（单端、Y 正、12 位）
{
    return TP_Read_AD(0x90);
}

// 读取压力值（Z1 和 Z2）
static uint16_t TP_ReadPressure(void)
// 私有函数：读触摸压力（Z1/Z2），数值越小表示按得越重
{
    uint16_t z1 = TP_Read_AD(0xB1);
    // 读 Z1 通道
    uint16_t z2 = TP_Read_AD(0xC1);
    // 读 Z2 通道
    if (z1 == 0) return 0;
    // Z1 为 0 说明没有触摸，直接返回 0（防止下面除零）
    return (z2 * 100) / z1;   // 简单压力值
    // 用 Z2*100/Z1 作为一个相对压力值，越大压力越大
}

void TP_Init(void)
// 触摸初始化：片选拉高、等待稳定、空读一次
{
    TP_CS_SET;
    // 触摸片选拉高（不选中）
   HAL_Delay(10);  // ✅ 必须用这个
   // 等待 10ms 让 XPT2046 上电稳定
    TP_ReadX();  // 稳定
    // 空读一次 X 通道，让芯片内部 ADC 进入正常状态
}

 // 新增：检测触摸是否按下
static uint8_t TP_IsPressed(void)
// 私有函数：判断当前是否按下触摸屏
{
    uint16_t z1 = TP_Read_AD(0xB1);
    // 读 Z1 通道 AD 值
    uint16_t z2 = TP_Read_AD(0xC1);
    // 读 Z2 通道 AD 值
	/* 移植时删除：原工程在这里往 USART2(RS485) 打印 z1/z2 调试信息，会干扰 Modbus 总线 */
// （原工程在这里用 sprintf 往 USART2 打 z1/z2，会污染 RS485 总线，移植时已删）
    
    // 常见触摸阈值：Z1 < 1000 或 Z2 < 1000 即认为按下（可微调）
    if (z1 >50 && z2 < 3000)  // 阈值根据实际触摸调试
    // 判断条件：Z1 足够大（有按压）且 Z2 小于 3000，认为手指按下；阈值可按实际屏调
        return 1;
        // 按下返回 1
    else
        return 0;
        // 未按下返回 0
}

uint8_t TP_Get_Calibrated(uint16_t *x, uint16_t *y)
// 读触摸坐标并换算成屏幕像素坐标：成功返回 1，未触摸返回 0
{
    // ========== 1. 压力检测（滤除无触摸噪声） ==========
// ========== 第一步：压力检测，滤掉没触摸时的噪声 ==========
    // 1. 先判断是否按下
    if (!TP_IsPressed())
    // 没有按下直接返回 0
        return 0;

		
		    //====触摸按下：亮屏+重置空闲计时====
    idle_tick = xTaskGetTickCount();
    // 触摸按下算一次操作：重置空闲计时，防止 10s 息屏
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_SET);
    // 点亮背光（PA8 拉高）
    lcd_bl_en = 1;
    // 记录背光状态为亮
		
		
    // 2. 读取坐标
    uint16_t raw_x = TP_ReadX();
    // 读 X 通道原始 AD 值
    uint16_t raw_y = TP_ReadY();
    // 读 Y 通道原始 AD 值

    // ========== 3. 范围滤波（关闭，避免误判） ==========
    // if (raw_x < 200 || raw_x > 4095 || raw_y < 200 || raw_y > 4095)
    //     return 0;

    // ========== 4. 映射（使用你已经验证正确的宏配置） ==========
    int16_t lcd_x, lcd_y;

    // ? 正确适配 2.8寸屏
    #define TOUCH_SWAP_XY    1
    // TOUCH_SWAP_XY=1：X/Y 交换（横屏时触摸芯片的 X/Y 和屏幕方向不一致）
    #define TOUCH_MIRROR_X   1
    // TOUCH_MIRROR_X=1：X 方向镜像
    #define TOUCH_MIRROR_Y   1
    // TOUCH_MIRROR_Y=1：Y 方向镜像




    #define TX_MIN   170
    // X 方向校准：原始 AD 最小值（对应屏幕左/右边缘）
    #define TX_MAX   1900
    // X 方向校准：原始 AD 最大值
    #define TY_MIN   190
    // Y 方向校准：原始 AD 最小值
    #define TY_MAX   1900
    // Y 方向校准：原始 AD 最大值

#if TOUCH_SWAP_XY == 0
    lcd_x = (raw_x - TX_MIN) * (LCD_W - 1) / (TX_MAX - TX_MIN);
    // 不交换时：raw_x 线性映射到 0~319，raw_y 映射到 0~239
    lcd_y = (raw_y - TY_MIN) * (LCD_H - 1) / (TY_MAX - TY_MIN);
    
#else
    lcd_x = (raw_y - TY_MIN) * (LCD_W - 1) / (TY_MAX - TY_MIN);
    // 交换时：raw_y 映射到屏幕 X 轴 0~319
    lcd_y = (raw_x - TX_MIN) * (LCD_H - 1) / (TX_MAX - TX_MIN);
    // raw_x 映射到屏幕 Y 轴 0~239
#endif

    if (TOUCH_MIRROR_X) lcd_x = (LCD_W - 1) - lcd_x;
    // X 方向镜像翻转
    if (TOUCH_MIRROR_Y) lcd_y = (LCD_H - 1) - lcd_y;
    // Y 方向镜像翻转

    if (lcd_x < 0) lcd_x = 0;
    // 限幅：坐标不能小于 0
    if (lcd_x >= LCD_W) lcd_x = LCD_W - 1;
    // 限幅：坐标不能超过 319
    if (lcd_y < 0) lcd_y = 0;
    // 限幅：坐标不能小于 0
    if (lcd_y >= LCD_H) lcd_y = LCD_H - 1;
    // 限幅：坐标不能超过 239

    *x = (uint16_t)lcd_x;
    // 输出换算好的 X 坐标
    *y = (uint16_t)lcd_y;
    // 输出换算好的 Y 坐标
    return 1;
    // 返回 1 表示这次读到了有效触摸
}
