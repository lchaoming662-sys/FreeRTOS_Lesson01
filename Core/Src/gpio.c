/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"
// 只包含 gpio.h，MX_GPIO_Init 的声明在里面；引脚宏（RS485_DE_Pin、LED1_Pin 等）在 main.h

/* USER CODE BEGIN 0 */
/*
 * 引脚分配（与参考工程 F411 逐脚一致，F407ZGT6 LQFP144 全部引出）：
 *   PB0  RS485_DE    RS485 收发方向：1=发送 0=接收
 *   PB1  预留输出     上电默认低
 *   PB3  红灯        1=离线  0=在线（正常）
 *   PB4  绿灯        1=空闲  0=补传中
 *   PB6  LCD_CS      片选
 *   PB7  LCD_RS      数据/命令
 *   PB10 TP_CS       触摸片选
 *   PB12 FLASH_CS    W25Q64/EN25Q64 片选
 *   PA8  LCD_BL      背光：1=亮 0=熄
 *   PA11 LCD_RST     复位（低有效）
 *   PA15 在线灯      1=补传中/在线
 *   PD12 LED1 / PD13 LED2  板载 LED（保留，可做心跳指示）
 *   PA0  KEY         板载按键输入
 */
/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  // GPIO 初始化结构体：后面每配置一组引脚都复用它，所以每组都要重新赋 Pin/Mode/Pull/Speed

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  // 使能 GPIOC 时钟：按键/板载外设可能用到 PC 口（HAL 库操作寄存器前必须先开时钟）
  __HAL_RCC_GPIOH_CLK_ENABLE();
  // 使能 GPIOH 时钟：HSE 晶振引脚在 PH0/PH1，不开时钟时钟源起不来
  __HAL_RCC_GPIOA_CLK_ENABLE();
  // 使能 GPIOA 时钟：PA8 背光、PA11 LCD 复位、PA15 在线灯、PA0 按键
  __HAL_RCC_GPIOB_CLK_ENABLE();
  // 使能 GPIOB 时钟：RS485_DE、状态灯、LCD/触摸/Flash 片选都在 B 口
  __HAL_RCC_GPIOD_CLK_ENABLE();
  // 使能 GPIOD 时钟：板载 LED1（PD12）、LED2（PD13）

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, RS485_DE_Pin|GPIO_PIN_1, GPIO_PIN_RESET);
  // 先写电平再配方向（下面才配置成输出），避免配置瞬间出现毛刺：PB0=0 让 RS485 处于接收态，PB1=0 预留脚保持低

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_12|GPIO_PIN_3|GPIO_PIN_4
                          |GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_SET);
                          // B 口这组先全部置高：PB6/PB7（LCD_CS/LCD_RS）、PB10（TP_CS）、PB12（FLASH_CS）拉高表示不选中；PB3/PB4 红灯绿灯默认灭（低有效）

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
  // PA8 先置高：打开 LCD 背光

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11|GPIO_PIN_15, GPIO_PIN_RESET);
  // PA11=0：LCD 复位脚默认低（低有效，初始化时再拉高释放）；PA15=0：在线灯灭

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LED1_Pin|LED2_Pin, GPIO_PIN_RESET);
  // PD12/PD13 置低：板载 LED1/LED2 默认熄灭

  /*Configure GPIO pin : KEY_Pin */
  GPIO_InitStruct.Pin = KEY_Pin;
  // 配置 PA0（KEY）为普通输入：无上下拉，按下读到低电平（板上有外部上拉/按键接地）
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(KEY_GPIO_Port, &GPIO_InitStruct);
  // 把 KEY 的配置写入 GPIOA

  /*Configure GPIO pins : RS485_DE_Pin PB1 PB10 PB12
                           PB3 PB4 PB6 PB7 */
  GPIO_InitStruct.Pin = RS485_DE_Pin|GPIO_PIN_1|GPIO_PIN_10|GPIO_PIN_12
                          |GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_6|GPIO_PIN_7;
                          // B 口 8 个输出脚统一配置：RS485_DE(PB0)、PB1、TP_CS(PB10)、FLASH_CS(PB12)、红灯(PB3)、绿灯(PB4)、LCD_CS(PB6)、LCD_RS(PB7)
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  // 推挽输出：能主动输出高、低电平，适合片选/方向控制
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  // 无上下拉：外部电路已有确定电平，不需要内部电阻
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  // 低速档：这些脚都是开关量，不需要高速翻转，低速可减小 EMI 和功耗
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  // 把配置写入 GPIOB

  /*Configure GPIO pins : PA8 PA11 PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_11|GPIO_PIN_15;
  // A 口 3 个输出脚：PA8 背光、PA11 LCD 复位、PA15 在线灯
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  // 把配置写入 GPIOA

  /*Configure GPIO pins : LED1_Pin LED2_Pin */
  GPIO_InitStruct.Pin = LED1_Pin|LED2_Pin;
  // D 口 2 个输出脚：板载 LED1（PD12）、LED2（PD13）
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
  // 把配置写入 GPIOD

}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */

