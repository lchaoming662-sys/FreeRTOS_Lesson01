#ifndef MODBUS_H
// 头文件保护宏
#define MODBUS_H
#include "stdint.h"
// 标准整数类型
#include "stm32f4xx.h"
// STM32F4 寄存器定义

#define RS485_TX  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)
// RS485 切发送态：DE 脚（PB0）输出高电平
#define RS485_RX  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
// RS485 切接收态：DE 脚输出低电平


int Modbus_Get_Temp(float *temp,float *shi);
// 读温湿度传感器（兼容旧接口），成功返回 1

uint16_t CRC_16_MODBUS(uint8_t *data,uint8_t len,uint8_t flag);
// 计算 Modbus CRC16：flag=1 按位法，flag=0 查表法






//单从机配置结构体
typedef struct
// 单从机配置结构体
{
    uint8_t  dev_addr;    //从机地址
    // 从机地址（1~247）
    uint8_t  func;       //功能码
    // 功能码（本工程只用 0x03 读保持寄存器）
    uint16_t reg_start;  //起始寄存器
    // 起始寄存器地址
    uint16_t reg_num;    //寄存器个数
    // 要读的寄存器个数
    uint16_t err_cnt;    //连续失败次数
    // 连续失败次数（预留统计用）
    float    val1;       //数据1
    // 读到的第 1 个数据（温湿度从机=温度，光照从机=光照）
    float    val2;       //数据2
    // 读到的第 2 个数据（温湿度从机=湿度）
}ModDev_t;

extern ModDev_t dev_list[];
// 从机列表（定义在 modbus.c）
extern uint8_t dev_cnt;
// 从机个数（定义在 modbus.c）

//通用读寄存器接口（替换原来固定地址Modbus_Get_Temp）
uint8_t Modbus_Read_Dev(uint8_t addr,uint8_t func,uint16_t reg,uint16_t regcnt,uint16_t *buf);
// 通用读寄存器接口：任意从机/起始地址/数量

//整表轮询入口
void Modbus_Poll_AllDev(void);
// 整表轮询入口：把所有从机读一遍




#endif
