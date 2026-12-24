#include "lcd.h"
// LCD 驱动头文件：声明本文件对外提供的函数，以及引脚宏（实际在 touch.h 里）
#include "spi.h"
// SPI 头文件：拿到 hspi1 句柄
#include "touch.h"
// 触摸头文件：LCD_CS/LCD_RS/LCD_RST/LCD_LED_ON 等引脚宏定义在这里
#include "stdlib.h"
// 标准库：abs() 取绝对值（画线用）

extern SPI_HandleTypeDef hspi1;
// SPI1 句柄定义在 spi.c：LCD 和触摸共用这条 SPI

static void LCD_SPI_Write(uint8_t data)
// 私有函数：通过 SPI1 发送 1 个字节，超时 100ms
{
    HAL_SPI_Transmit(&hspi1, &data, 1, 100);
    // HAL_SPI_Transmit：阻塞发送 1 字节，超时返回错误就放弃
}

void LCD_WR_REG(uint8_t cmd)
// 写命令：RS=0 表示这一字节是寄存器命令号
{
    LCD_CS_CLR;
    // 片选拉低：选中 LCD
    LCD_RS_CLR;
    // RS 拉低：命令模式
    LCD_SPI_Write(cmd);
    // 发送命令字节
    LCD_CS_SET;
    // 片选拉高：结束本次传输
}

void LCD_WR_DATA(uint8_t data)
// 写数据：RS=1 表示这一字节是寄存器参数或显存数据
{
    LCD_CS_CLR;
    // 片选拉低
    LCD_RS_SET;
    // RS 拉高：数据模式
    LCD_SPI_Write(data);
    // 发送数据字节
    LCD_CS_SET;
    // 片选拉高
}

void LCD_SetWindows(uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2)
// 设置写入窗口：告诉 ILI9341 接下来像素写到哪个矩形区域
{
    LCD_WR_REG(0x2A);
    // 0x2A 列地址设置命令
    LCD_WR_DATA(x1>>8);
    // 起始列 x1 的高 8 位
    LCD_WR_DATA(x1);
    // 起始列 x1 的低 8 位
    LCD_WR_DATA(x2>>8);
    // 结束列 x2 的高 8 位
    LCD_WR_DATA(x2);
    // 结束列 x2 的低 8 位

    LCD_WR_REG(0x2B);
    // 0x2B 行地址设置命令
    LCD_WR_DATA(y1>>8);
    // 起始行 y1 的高 8 位
    LCD_WR_DATA(y1);
    // 起始行 y1 的低 8 位
    LCD_WR_DATA(y2>>8);
    // 结束行 y2 的高 8 位
    LCD_WR_DATA(y2);
    // 结束行 y2 的低 8 位

    LCD_WR_REG(0x2C);
    // 0x2C 写显存命令：之后连续写入的数据都会填进上面设好的窗口
}

void LCD_Init(void)
// LCD 初始化：硬件复位 + 写 ILI9341 寄存器序列 + 开显示 + 开背光
{
    LCD_RST_CLR;
    // 拉低复位脚（PA11），开始硬件复位
    HAL_Delay(100);
    // 保持低电平 100ms
    LCD_RST_SET;
    // 拉高释放复位
    HAL_Delay(100);
    // 复位后等待 100ms 让芯片内部稳定

    LCD_WR_REG(0xCF);
    // 0xCF 电源控制 B：设置内部参考电压和升压参数
    LCD_WR_DATA(0x00);
// 以下每个 LCD_WR_REG(0xXX) 都是选一个寄存器，紧跟的 LCD_WR_DATA 是写进去的参数
    LCD_WR_DATA(0xC1);
    LCD_WR_DATA(0X30);
    LCD_WR_REG(0xED);
    // 0xED 电源控制：设置内部电源时序
    LCD_WR_DATA(0x64);
    LCD_WR_DATA(0x03);
    LCD_WR_DATA(0X12);
    LCD_WR_DATA(0X81);
    LCD_WR_REG(0xE8);
    // 0xE8 驱动时序控制 A
    LCD_WR_DATA(0x85);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x7A);
    LCD_WR_REG(0xCB);
    // 0xCB 电源控制 A
    LCD_WR_DATA(0x39);
    LCD_WR_DATA(0x2C);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x34);
    LCD_WR_DATA(0x02);
    LCD_WR_REG(0xF7);
    // 0xF7 Pump 比例控制
    LCD_WR_DATA(0x20);
    LCD_WR_REG(0xEA);
    // 0xEA 驱动时序控制 B
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x00);

    LCD_WR_REG(0xC0);
    // 0xC0 电源控制 1：设置 GVDD 电压
    LCD_WR_DATA(0x10);
    LCD_WR_REG(0xC1);
    // 0xC1 电源控制 2：设置 VGH/VGL 电压
    LCD_WR_DATA(0x10);
    LCD_WR_REG(0xC5);
    // 0xC5 VCOM 控制 1
    LCD_WR_DATA(0x45);
    LCD_WR_DATA(0x15);
    LCD_WR_REG(0xC7);
    // 0xC7 VCOM 控制 2
    LCD_WR_DATA(0x90);

    LCD_WR_REG(0x36);
    // 0x36 存储器访问控制（MADCTL）：0x68 = 横屏显示 + BGR 像素顺序
    LCD_WR_DATA(0x68);
// 若屏幕颜色红蓝反了，把 0x68 改成 0x60；若显示方向不对，改这里的高 3 位


// 横屏 320x240 必须加这两行！
// —— 横屏 320x240 必须把列范围设成 0~319、行范围设成 0~239，否则刷新会错位 ——
LCD_WR_REG(0x2A);	// 设置列地址
// 0x2A 设置列地址范围：起始列 0，结束列 319（0x013F）
LCD_WR_DATA(0x00);	// 起始X = 0
LCD_WR_DATA(0x00);
LCD_WR_DATA(0x01);	// 结束X = 320-1
// 结束列 = 320-1 = 319 的高字节 0x01
LCD_WR_DATA(0x3F);

LCD_WR_REG(0x2B);	// 设置行地址
// 0x2B 设置行地址范围：起始行 0，结束行 239（0x00EF）
LCD_WR_DATA(0x00);	// 起始Y = 0
LCD_WR_DATA(0x00);
LCD_WR_DATA(0x00);	// 结束Y = 240-1
LCD_WR_DATA(0xEF);
    LCD_WR_REG(0x3A);
    // 0x3A 像素格式：0x55 = 16 位 RGB565（与 LVGL 的 16 位色深对应）
    LCD_WR_DATA(0x55);
// 注意：LVGL 那边 lv_conf.h 里 LV_COLOR_16_SWAP 必须是 1，两边字节序才一致

    LCD_WR_REG(0xB1);
    // 0xB1 帧率控制：设置正常模式下的刷新率分频
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x1A);

    LCD_WR_REG(0xB6);
    // 0xB6 显示功能控制：设置扫描方向和灰阶
    LCD_WR_DATA(0x0A);
    LCD_WR_DATA(0xA2);

    LCD_WR_REG(0xF2);
    // 0xF2 关闭 3-Gamma 功能
    LCD_WR_DATA(0x00);
    LCD_WR_REG(0x26);
    // 0x26 Gamma 曲线选择
    LCD_WR_DATA(0x01);

    LCD_WR_REG(0xE0);
    // 0xE0 正极性 Gamma 曲线参数（15 个字节）
    LCD_WR_DATA(0x0F);
    LCD_WR_DATA(0x29);
    LCD_WR_DATA(0x24);
    LCD_WR_DATA(0x0C);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x09);
    LCD_WR_DATA(0x4E);
    LCD_WR_DATA(0x78);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x09);
    LCD_WR_DATA(0x14);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x17);
    LCD_WR_DATA(0x11);
    LCD_WR_DATA(0x00);

    LCD_WR_REG(0xE1);
    // 0xE1 负极性 Gamma 曲线参数（15 个字节）
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x16);
    LCD_WR_DATA(0x1B);
    LCD_WR_DATA(0x04);
    LCD_WR_DATA(0x11);
    LCD_WR_DATA(0x07);
    LCD_WR_DATA(0x31);
    LCD_WR_DATA(0x33);
    LCD_WR_DATA(0x42);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x0F);
    LCD_WR_DATA(0x0B);
    LCD_WR_DATA(0x28);
    LCD_WR_DATA(0x2F);
    LCD_WR_DATA(0x0F);

    LCD_WR_REG(0x11);
    // 0x11 退出睡眠模式
    HAL_Delay(120);
    // 等待 120ms 让内部电路稳定
    LCD_WR_REG(0x29);
    // 0x29 打开显示

    LCD_LED_ON;
    // 打开背光（PA8 拉高）
}

void LCD_WritePixels(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color_p, uint32_t pixel_count)
// 批量写像素：把一段 RGB565 像素数据写进指定矩形窗口（LVGL 刷新回调最终调它）
{
    LCD_SetWindows(x1, y1, x2, y2);
    // 先设置写入窗口
    LCD_CS_CLR;
    // 片选拉低
    LCD_RS_SET;
    // RS 拉高：后面全是显存数据
    
    uint8_t *bytes = (uint8_t *)color_p;
    // 把 16 位颜色数组当成字节流来发（SPI 按字节传输）
    uint32_t remaining = pixel_count * sizeof(*color_p);
    // 剩余要发送的字节数 = 像素个数 × 2
    while (remaining != 0U) {
        // 循环分批发送，直到发完
        uint16_t chunk = remaining > 32768U ? 32768U : remaining;
        // 每批最多 32768 字节（HAL 的 len 参数是 uint16_t，不能超过 65535）
        if (HAL_SPI_Transmit(&hspi1, bytes, chunk, 500) != HAL_OK)
        // 发送这一批，超时 500ms；失败就退出循环
            break;
            // 继续发下一批
        remaining -= chunk;
        // 指针前移
        bytes += chunk;
    }

    LCD_CS_SET;
    // 片选拉高：结束传输
}

void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
// 区域填充：把矩形区域填成同一个颜色
{
    uint32_t total = (x2 - x1 + 1) * (y2 - y1 + 1);
    // 总像素数 = 宽 × 高
    LCD_SetWindows(x1, y1, x2, y2);
    // 设置写入窗口
    LCD_CS_CLR;
    // 片选拉低
    LCD_RS_SET;
    // RS 拉高：数据模式
    for (uint32_t i = 0; i < total; i++) {
        // 逐个像素发送颜色值（每像素 2 字节）
        HAL_SPI_Transmit(&hspi1, (uint8_t*)&color, 2, 100);
        // HAL_SPI_Transmit 发送 2 字节颜色
    }
    LCD_CS_SET;
    // 片选拉高
}

//    ?     ?   Bresenham  ?
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
// Bresenham 画线算法：在两点之间画一条直线，只用整数加减和比较，不用浮点
{
    int16_t dx = abs(x2 - x1);
    // dx = |x2-x1|，水平方向的总步数
    int16_t dy = abs(y2 - y1);
    // dy = |y2-y1|，垂直方向的总步数
    int16_t sx = x1 < x2 ? 1 : -1;
    // sx：x 方向每步走 +1 还是 -1
    int16_t sy = y1 < y2 ? 1 : -1;
    // sy：y 方向每步走 +1 还是 -1
    int16_t err = dx - dy;
    // err：误差项初值 dx - dy
    int16_t e2;
    // e2：误差的两倍，用来判断该往哪个方向走

    while (1)
    // 循环直到走到终点
    {
        LCD_DrawPoint(x1, y1, color);
        // 先画当前点
        if (x1 == x2 && y1 == y2) break;
        // 到达终点就结束
        e2 = 2 * err;
        // 误差乘 2
        if (e2 > -dy) { err -= dy; x1 += sx; }
        // 误差大于 -dy：x 方向走一步，err 减去 dy
        if (e2 <  dx) { err += dx; y1 += sy; }
        // 误差小于 dx：y 方向走一步，err 加上 dx
    }
}

//   ?   ??     3x3 ? ?  飩
void LCD_DrawBigPoint(uint16_t x, uint16_t y, uint16_t color)
// 画一个 3x3 的粗点（以 (x,y) 为中心的小方块）
{
    int16_t x1 = x - 1;
    // 左上角坐标
    int16_t y1 = y - 1;
    // 左上角坐标
    int16_t x2 = x + 1;
    // 右下角坐标
    int16_t y2 = y + 1;
    // 右下角坐标
    //  ? ü 
    if (x1 < 0) x1 = 0;
    // 边界裁剪：越出屏幕左边的部分截掉
    if (y1 < 0) y1 = 0;
    // 边界裁剪：越出屏幕上边的部分截掉
    if (x2 >= LCD_W) x2 = LCD_W - 1;
    // 边界裁剪：越出屏幕右边的部分截掉
    if (y2 >= LCD_H) y2 = LCD_H - 1;
    // 边界裁剪：越出屏幕下边的部分截掉
    LCD_Fill(x1, y1, x2, y2, color);
    // 把裁剪后的矩形填成指定颜色
}

void LCD_Clear(uint16_t color)
// 全屏清屏：把整屏填成同一个颜色
{
    LCD_SetWindows(0,0,LCD_W-1,LCD_H-1);
    // 设置窗口为整屏 0,0 ~ 319,239
    uint8_t h = color>>8;
    // 颜色高字节
    uint8_t l = color&0xFF;
    // 颜色低字节
    LCD_CS_CLR;
    // 片选拉低
    LCD_RS_SET;
    // RS 拉高：数据模式
    for(int i=0;i<LCD_W*LCD_H;i++){
        // 逐像素写两字节颜色
        LCD_SPI_Write(h);
        // 先发高字节
        LCD_SPI_Write(l);
        // 再发低字节
    }
    LCD_CS_SET;
    // 片选拉高
}

void LCD_DrawPoint(uint16_t x,uint16_t y,uint16_t color)
// 画单个像素点：把窗口设成 1x1 再写一个颜色
{
    LCD_SetWindows(x,y,x,y);
    // 设置 1x1 窗口
    LCD_CS_CLR;
    // 片选拉低
    LCD_RS_SET;
    // RS 拉高
    LCD_SPI_Write(color >> 8);
    // 发颜色高字节
    LCD_SPI_Write(color & 0xFF);
    // 发颜色低字节
    LCD_CS_SET;
    // 片选拉高
}

//       
void LCD_DrawRectangle(uint16_t x1,uint16_t y1,uint16_t x2,uint16_t y2,uint16_t color)
// 画矩形（注意：这里是“填充整个矩形”，不是只画边框）
{
    uint16_t x,y;
    for(x=x1;x<=x2;x++){
        // x 从 x1 遍历到 x2
        for(y=y1;y<=y2;y++){
            // y 从 y1 遍历到 y2
            LCD_DrawPoint(x,y,color);
            // 逐点写入颜色
        }
    }
}

//   ? ? 
void LCD_ShowChar(uint16_t x,uint16_t y,uint8_t num,uint16_t color)
// 显示一个 8x16 的 ASCII 字符
{
    uint8_t temp,pos,t;
    num=num-' ';
    // 字符编码减去空格，得到字模表里的下标
    for(pos=0;pos<16;pos++)
    // 16 行，每行 8 个像素
    {
        //       ?  ASCII  ?      ?  ?   ?   
        temp=0x01;
// ⚠ 注意：这里没有取字模数组，temp 固定从 0x01 开始右移，实际每行只在 x 列画 1 个点
        for(t=0;t<8;t++)
        {
            if(temp&0x01)
// （占位实现，界面的文字显示走 LVGL 字库，不依赖这个函数）
                LCD_DrawPoint(x+t,y+pos,color);
                // 该位为 1 就点亮这个像素
            temp>>=1;
            // 右移一位，检查下一列
        }
    }
}

//   ? ?   
void LCD_ShowString(uint16_t x,uint16_t y,char *str,uint16_t color)
// 显示字符串：逐个字符调用 LCD_ShowChar，每字符占 8 列
{
    while(*str)
    // 遍历字符串直到结束符 '\0'
    {
        LCD_ShowChar(x,y,*str,color);
        // 画当前字符
        x+=8;
        // x 前进 8 个像素（一个字符宽）
        if(x>LCD_W-8)
        // 到达屏幕右边界就换行
        {
            x=0;
            // 回到行首
            y+=16;
            // 下移 16 个像素（一行高）
        }
        str++;
        // 指向下一个字符
    }
}
