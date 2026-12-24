/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dma.c
  * @brief   This file provides code for the configuration
  *          of all the requested memory to memory DMA transfers.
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
#include "dma.h"
// 只包含 dma.h，声明 MX_DMA_Init

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure DMA                                                              */
/*----------------------------------------------------------------------------*/

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/**
  * Enable DMA controller clock
  */
void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();
  // 使能 DMA2 控制器时钟：USART1 的 RX/TX 挂在 DMA2 上，不开时钟 DMA 传输不会动

  /* DMA interrupt init */
  /* DMA2_Stream2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 5, 0);
  // DMA2 Stream2 中断优先级 5（对应 USART1_RX 的 DMA 流，通道在 usart.c 的 MSP 里绑定）
  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);
  // 使能 DMA2 Stream2 中断：用于 RX 传输完成/半传输等事件
  /* DMA2_Stream7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 5, 0);
  // DMA2 Stream7 中断优先级 5（对应 USART1_TX 的 DMA 流）
  HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);
  // 使能 DMA2 Stream7 中断

}

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */

