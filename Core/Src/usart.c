/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
#include "usart.h"

/* USER CODE BEGIN 0 */
/*
 * USART1 (PA9/PA10, 115200) -> ESP8266，RX 走 DMA2_Stream2 + 空闲中断
 *                              (HAL_UARTEx_ReceiveToIdle_DMA)，TX 用阻塞发送
 * USART2 (PA2/PA3, 9600)    -> RS485 (Modbus RTU)，DE 由 PB0 控制
 */
/* USER CODE END 0 */

UART_HandleTypeDef huart1;
// USART1 句柄：接 ESP8266（WiFi 模块），115200 8N1
UART_HandleTypeDef huart2;
// USART2 句柄：接 RS485 收发器，9600 8N1，用于 Modbus RTU
DMA_HandleTypeDef hdma_usart1_rx;
// USART1 接收 DMA 句柄：外设 USART1 -> 内存（DMA2_Stream2 通道 4）
DMA_HandleTypeDef hdma_usart1_tx;
// USART1 发送 DMA 句柄：内存 -> 外设 USART1（DMA2_Stream7 通道 4）

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  // 选择 USART1 外设
  huart1.Init.BaudRate = 115200;
  // 波特率 115200：ESP8266 默认串口速率
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  // 数据位 8 位
  huart1.Init.StopBits = UART_STOPBITS_1;
  // 停止位 1 位
  huart1.Init.Parity = UART_PARITY_NONE;
  // 无校验（8N1）
  huart1.Init.Mode = UART_MODE_TX_RX;
  // 允许发送和接收
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  // 无硬件流控（只用 TX/RX 两根线）
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  // 16 倍过采样：抗噪性能更好
  if (HAL_UART_Init(&huart1) != HAL_OK)
  // 初始化 USART1：内部会调用 HAL_UART_MspInit 配置时钟/引脚/DMA/中断
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}
/* USART2 init function */

void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  // 选择 USART2 外设
  huart2.Init.BaudRate = 9600;
  // 波特率 9600：与 RS485 上的 Modbus 传感器一致
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  // 数据位 8 位
  huart2.Init.StopBits = UART_STOPBITS_1;
  // 停止位 1 位
  huart2.Init.Parity = UART_PARITY_NONE;
  // 无校验（8N1）
  huart2.Init.Mode = UART_MODE_TX_RX;
  // 允许发送和接收
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  // 无硬件流控（RS485 是半双工，靠 DE 引脚控制方向）
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  // 16 倍过采样
  if (HAL_UART_Init(&huart2) != HAL_OK)
  // 初始化 USART2：内部会调用 HAL_UART_MspInit 配置 PA2/PA3 和中断
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART1)
  // 判断是 USART1 的底层初始化（由 HAL_UART_Init 自动回调）
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();
    // 使能 USART1 时钟

    __HAL_RCC_GPIOA_CLK_ENABLE();
    // 使能 GPIOA 时钟：PA9/PA10 在 A 口
    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    // PA9 复用为 USART1_TX
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    // 复用推挽输出：串口发送脚由外设控制
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    // 上拉：串口线空闲时必须保持高电平，防止悬空误触发
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    // 非常高速度：串口引脚翻转快，选最高档保证波形
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    // 复用功能编号 AF7（F4 系列 USART1/2/3 都是 AF7）
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    // 把 PA9 配置写入 GPIOA

    GPIO_InitStruct.Pin = GPIO_PIN_10;
    // PA10 复用为 USART1_RX
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    // 复用推挽（RX 脚由外设输入，模式选 AF 即可）
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    // 无上下拉：ESP8266 的 TX 会主动驱动这根线
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    // 非常高速度
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    // 复用功能 AF7
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    // 把 PA10 配置写入 GPIOA

    /* USART1 DMA Init */
    /* USART1_RX Init */
    hdma_usart1_rx.Instance = DMA2_Stream2;
    // 接收 DMA 选 DMA2 的 Stream2
    hdma_usart1_rx.Init.Channel = DMA_CHANNEL_4;
    // 通道 4：F4 的 USART1_RX 固定映射到 DMA2 Stream2 Channel4
    hdma_usart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    // 传输方向：外设 -> 内存（从 USART1 数据寄存器搬到内存缓冲区）
    hdma_usart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    // 外设地址不递增：USART1 的数据寄存器地址固定
    hdma_usart1_rx.Init.MemInc = DMA_MINC_ENABLE;
    // 内存地址递增：接收的字节依次写入缓冲区
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    // 外设数据宽度：字节
    hdma_usart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    // 内存数据宽度：字节
    hdma_usart1_rx.Init.Mode = DMA_NORMAL;
    // 普通模式：一次接收启动搬一缓冲，不循环
    hdma_usart1_rx.Init.Priority = DMA_PRIORITY_LOW;
    // DMA 通道优先级：低（串口接收不抢总线）
    hdma_usart1_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    // 关闭 FIFO：字节对齐直接用直接模式
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
    // 初始化 DMA 并写入寄存器
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmarx,hdma_usart1_rx);
    // 把 RX DMA 句柄挂到 huart1 上：之后 HAL_UARTEx_ReceiveToIdle_DMA 才能用

    /* USART1_TX Init */
    hdma_usart1_tx.Instance = DMA2_Stream7;
    // 发送 DMA 选 DMA2 的 Stream7
    hdma_usart1_tx.Init.Channel = DMA_CHANNEL_4;
    // 通道 4：USART1_TX 固定映射到 DMA2 Stream7 Channel4
    hdma_usart1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    // 传输方向：内存 -> 外设（把缓冲区数据搬到 USART1 发送）
    hdma_usart1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    // 外设地址不递增
    hdma_usart1_tx.Init.MemInc = DMA_MINC_ENABLE;
    // 内存地址递增：依次读缓冲区
    hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    // 外设数据宽度：字节
    hdma_usart1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    // 内存数据宽度：字节
    hdma_usart1_tx.Init.Mode = DMA_NORMAL;
    // 普通模式：发完一包就停
    hdma_usart1_tx.Init.Priority = DMA_PRIORITY_LOW;
    // DMA 优先级：低
    hdma_usart1_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    // 关闭 FIFO
    if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK)
    // 初始化 DMA 并写入寄存器
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmatx,hdma_usart1_tx);
    // 把 TX DMA 句柄挂到 huart1 上

    /* USART1 interrupt Init */
    HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
    // USART1 中断优先级 5：用于空闲中断和 DMA 接收完成回调
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    // 使能 USART1 中断
  /* USER CODE BEGIN USART1_MspInit 1 */

  /* USER CODE END USART1_MspInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  // 判断是 USART2 的底层初始化
  {
  /* USER CODE BEGIN USART2_MspInit 0 */

  /* USER CODE END USART2_MspInit 0 */
    /* USART2 clock enable */
    __HAL_RCC_USART2_CLK_ENABLE();
    // 使能 USART2 时钟

    __HAL_RCC_GPIOA_CLK_ENABLE();
    // 使能 GPIOA 时钟：PA2/PA3 在 A 口
    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3;
    // PA2=USART2_TX、PA3=USART2_RX，一起配置
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    // 无上下拉：RS485 收发器芯片输出会驱动总线
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    // 非常高速度
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    // 复用功能 AF7
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    // 把 PA2/PA3 配置写入 GPIOA

    /* USART2 interrupt Init */
    HAL_NVIC_SetPriority(USART2_IRQn, 5, 0);
    // USART2 中断优先级 5（本工程主要用阻塞收发，保留中断给 HAL 内部使用）
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    // 使能 USART2 中断
  /* USER CODE BEGIN USART2_MspInit 1 */

  /* USER CODE END USART2_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  // 反初始化 USART1（本工程运行时不调用，给 HAL 的 DeInit 用）
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();
    // 关闭 USART1 时钟

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);
    // 把 PA9/PA10 恢复为普通状态

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmarx);
    // 反初始化 RX DMA
    HAL_DMA_DeInit(uartHandle->hdmatx);
    // 反初始化 TX DMA

    /* USART1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
    // 关闭 USART1 中断
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  // 反初始化 USART2
  {
  /* USER CODE BEGIN USART2_MspDeInit 0 */

  /* USER CODE END USART2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART2_CLK_DISABLE();
    // 关闭 USART2 时钟

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);
    // 把 PA2/PA3 恢复为普通状态

    /* USART2 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    // 关闭 USART2 中断
  /* USER CODE BEGIN USART2_MspDeInit 1 */

  /* USER CODE END USART2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

