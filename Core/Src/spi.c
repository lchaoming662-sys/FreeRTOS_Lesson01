/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.c
  * @brief   This file provides code for the configuration
  *          of the SPI instances.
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
#include "spi.h"

/* USER CODE BEGIN 0 */
/*
 * SPI1 -> LCD(ILI9341) + 触摸(XPT2046)，APB2=84MHz，64 分频 -> 1.3125 MHz
 * SPI2 -> SPI Flash(W25Q64/EN25Q64)，APB1=42MHz，64 分频 -> 656.25 kHz
 * 参考工程(F411 @100MHz)同样用 64 分频；F407 主频更高，分频不变速率略降，
 * 对 LCD 刷屏和 Flash 读写都够用，且时序更稳。
 */
/* USER CODE END 0 */

SPI_HandleTypeDef hspi1;
// SPI1 句柄：接 LCD（ILI9341）和触摸芯片（XPT2046）
SPI_HandleTypeDef hspi2;
// SPI2 句柄：接板载 SPI Flash（EN25Q64）

/* SPI1 init function */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  hspi1.Instance = SPI1;
  // 选择 SPI1 外设
  hspi1.Init.Mode = SPI_MODE_MASTER;
  // 主机模式：STM32 产生时钟
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  // 双线全双工：MOSI 发、MISO 收同时可用
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  // 数据帧 8 位
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  // 时钟极性 CPOL=0：空闲时 SCK 为低电平
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  // 时钟相位 CPHA=0：第一个边沿（上升沿）采样
  hspi1.Init.NSS = SPI_NSS_SOFT;
  // 软件管理 NSS：片选由代码手动控制 GPIO（LCD_CS/TP_CS）
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  // 64 分频：84MHz / 64 = 1.3125MHz，ILI9341 和 XPT2046 都能稳定工作
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  // 高位先发（MSB first）
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  // 关闭 TI 时序模式：用标准 SPI 时序
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  // 关闭硬件 CRC 校验：LCD/触摸/Flash 协议里不需要
  hspi1.Init.CRCPolynomial = 10;
  // CRC 多项式默认值（关闭 CRC 时无效）
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  // 初始化 SPI1：内部会调用 HAL_SPI_MspInit 配置时钟和 PA5/6/7
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}
/* SPI2 init function */
void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  hspi2.Instance = SPI2;
  // 选择 SPI2 外设
  hspi2.Init.Mode = SPI_MODE_MASTER;
  // 主机模式
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  // 双线全双工
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  // 8 位数据帧
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  // CPOL=0，空闲低电平
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  // CPHA=0，第一边沿采样
  hspi2.Init.NSS = SPI_NSS_SOFT;
  // 软件片选：由 FLASH_CS（PB12）手动控制
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  // 64 分频：APB1 42MHz / 64 = 656.25kHz（EN25Q64 支持更高，这里保守取值）
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  // 高位先发
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  // 关闭 TI 模式
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  // 关闭 CRC 校验
  hspi2.Init.CRCPolynomial = 10;
  // CRC 多项式默认值
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  // 初始化 SPI2：内部会调用 HAL_SPI_MspInit 配置时钟和 PB13/14/15
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI1)
  // 判断是 SPI1 的底层初始化
  {
  /* USER CODE BEGIN SPI1_MspInit 0 */

  /* USER CODE END SPI1_MspInit 0 */
    /* SPI1 clock enable */
    __HAL_RCC_SPI1_CLK_ENABLE();
    // 使能 SPI1 时钟

    __HAL_RCC_GPIOA_CLK_ENABLE();
    // 使能 GPIOA 时钟：PA5/6/7 在 A 口
    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
    // PA5=SCK、PA6=MISO、PA7=MOSI 一起配置为复用
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    // 无上下拉：SPI 是推挽驱动，不需要
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    // 非常高速度：SPI 时钟较快，选最高档保证边沿
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    // 复用功能 AF5（SPI1/SPI2 都是 AF5）
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    // 把 PA5/6/7 配置写入 GPIOA

  /* USER CODE BEGIN SPI1_MspInit 1 */

  /* USER CODE END SPI1_MspInit 1 */
  }
  else if(spiHandle->Instance==SPI2)
  // 判断是 SPI2 的底层初始化
  {
  /* USER CODE BEGIN SPI2_MspInit 0 */

  /* USER CODE END SPI2_MspInit 0 */
    /* SPI2 clock enable */
    __HAL_RCC_SPI2_CLK_ENABLE();
    // 使能 SPI2 时钟

    __HAL_RCC_GPIOB_CLK_ENABLE();
    // 使能 GPIOB 时钟：PB13/14/15 在 B 口
    /**SPI2 GPIO Configuration
    PB13     ------> SPI2_SCK
    PB14     ------> SPI2_MISO
    PB15     ------> SPI2_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
    // PB13=SCK、PB14=MISO、PB15=MOSI 一起配置为复用
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    // 无上下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    // 非常高速度
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI2;
    // 复用功能 AF5
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    // 把 PB13/14/15 配置写入 GPIOB

  /* USER CODE BEGIN SPI2_MspInit 1 */

  /* USER CODE END SPI2_MspInit 1 */
  }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{

  if(spiHandle->Instance==SPI1)
  {
  /* USER CODE BEGIN SPI1_MspDeInit 0 */

  /* USER CODE END SPI1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI1_CLK_DISABLE();
    // 关闭 SPI1 时钟

    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7);
    // 把 PA5/6/7 恢复为普通状态

  /* USER CODE BEGIN SPI1_MspDeInit 1 */

  /* USER CODE END SPI1_MspDeInit 1 */
  }
  else if(spiHandle->Instance==SPI2)
  {
  /* USER CODE BEGIN SPI2_MspDeInit 0 */

  /* USER CODE END SPI2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI2_CLK_DISABLE();
    // 关闭 SPI2 时钟

    /**SPI2 GPIO Configuration
    PB13     ------> SPI2_SCK
    PB14     ------> SPI2_MISO
    PB15     ------> SPI2_MOSI
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);
    // 把 PB13/14/15 恢复为普通状态

  /* USER CODE BEGIN SPI2_MspDeInit 1 */

  /* USER CODE END SPI2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

