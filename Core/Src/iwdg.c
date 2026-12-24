/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    iwdg.c
  * @brief   This file provides code for the configuration
  *          of the IWDG instances.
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
#include "iwdg.h"

/* USER CODE BEGIN 0 */
/*
 * 独立看门狗：LSI ≈ 32kHz，256 分频 -> 125Hz
 * Reload = 2500-1 -> 溢出时间 = 2500 / 125 = 20s
 * Dog_task 每 3s 喂一次狗（HAL_IWDG_Refresh），系统卡死超过 20s 自动复位。
 */
/* USER CODE END 0 */

IWDG_HandleTypeDef hiwdg;
// 看门狗句柄：HAL 库通过它操作 IWDG 寄存器

/* IWDG init function */
void MX_IWDG_Init(void)
{

  /* USER CODE BEGIN IWDG_Init 0 */

  /* USER CODE END IWDG_Init 0 */

  /* USER CODE BEGIN IWDG_Init 1 */

  /* USER CODE END IWDG_Init 1 */
  hiwdg.Instance = IWDG;
  // 选择 IWDG 外设实例
  hiwdg.Init.Prescaler = IWDG_PRESCALER_256;
  // 预分频 256：LSI 32kHz / 256 = 125Hz，即计数器每 8ms 减 1
  hiwdg.Init.Reload = 2500-1;
  // 重装值 2500-1：计满 2500 个数溢出，2500 / 125Hz = 20s 后复位
  if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
  // 初始化并启动看门狗：IWDG 一旦启动就无法用软件关闭，之后必须定时喂狗
  {
    Error_Handler();
  }
  /* USER CODE BEGIN IWDG_Init 2 */

  /* USER CODE END IWDG_Init 2 */

}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

