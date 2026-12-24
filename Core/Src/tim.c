/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.c
  * @brief   This file provides code for the configuration
  *          of the TIM instances.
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
#include "tim.h"

/* USER CODE BEGIN 0 */
/*
 * TIM3 只做 LVGL 的 1ms 心跳：
 *   F407 @168MHz：APB1 = 42MHz，APB1 预分频≠1 时定时器时钟 = 2×APB1 = 84MHz
 *   Prescaler = 84-1 -> 计数频率 1MHz，Period = 1000-1 -> 1ms 溢出一次
 *   （参考工程 F411 @100MHz：APB1=50MHz -> 定时器 100MHz，所以是 100-1）
 * HAL 库的 SysTick 时基由 TIM6 提供（stm32f4xx_hal_timebase_tim.c），两者互不干扰。
 */
/* USER CODE END 0 */

TIM_HandleTypeDef htim3;
// TIM3 句柄：供 main.c 里 HAL_TIM_Base_Start_IT(&htim3) 使用

/* TIM3 init function */
void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  // 时钟源配置结构体：本工程用内部时钟（APB1 定时器时钟 84MHz）
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  // 主从模式配置结构体：不用触发输出，保持默认

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  // 选择 TIM3 外设
  htim3.Init.Prescaler = 84-1;
  // 预分频 84-1：84MHz / 84 = 1MHz 计数频率（F407 的 APB1 定时器时钟是 84MHz）
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  // 向上计数模式：从 0 计到 Period 再溢出
  htim3.Init.Period = 1000-1;
  // 自动重装值 1000-1：1MHz 下计 1000 个数 = 1ms 溢出一次
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  // 时钟分频不分频（用于滤波器采样时钟，这里不用）
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  // 关闭自动重装预装载：本工程不需要运行中动态改周期
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  // 把参数写入 TIM3 并完成初始化
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  // 时钟源选内部时钟（来自 APB1）
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  // 配置时钟源
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  // 触发输出选 RESET：不向其他定时器输出触发信号
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  // 关闭主从模式
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  // 写入主从配置
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* tim_baseHandle)
{

  if(tim_baseHandle->Instance==TIM3)
  // 只处理 TIM3 的 MSP 初始化，其他定时器不归这个函数管
  {
  /* USER CODE BEGIN TIM3_MspInit 0 */

  /* USER CODE END TIM3_MspInit 0 */
    /* TIM3 clock enable */
    __HAL_RCC_TIM3_CLK_ENABLE();
    // 使能 TIM3 时钟

    /* TIM3 interrupt Init */
    HAL_NVIC_SetPriority(TIM3_IRQn, 5, 0);
    // TIM3 中断优先级 5
    HAL_NVIC_EnableIRQ(TIM3_IRQn);
    // 使能 TIM3 中断：启动后每 1ms 进一次 TIM3_IRQHandler -> HAL_TIM_PeriodElapsedCallback
  /* USER CODE BEGIN TIM3_MspInit 1 */

  /* USER CODE END TIM3_MspInit 1 */
  }
}

void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef* tim_baseHandle)
{

  if(tim_baseHandle->Instance==TIM3)
  {
  /* USER CODE BEGIN TIM3_MspDeInit 0 */

  /* USER CODE END TIM3_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_TIM3_CLK_DISABLE();
    // 反初始化时关闭 TIM3 时钟

    /* TIM3 interrupt Deinit */
    HAL_NVIC_DisableIRQ(TIM3_IRQn);
    // 反初始化时关闭 TIM3 中断
  /* USER CODE BEGIN TIM3_MspDeInit 1 */

  /* USER CODE END TIM3_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

