/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_hal_timebase_tim.c
  * @brief   HAL time base based on the hardware TIM.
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
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_tim.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef        htim6;
// HAL 时基定时器句柄：FreeRTOS 占用了 SysTick，所以 HAL 的 1ms 时基改用 TIM6
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/**
  * @brief  This function configures the TIM6 as a time base source.
  *         The time source is configured  to have 1ms time base with a dedicated
  *         Tick interrupt priority.
  * @note   This function is called  automatically at the beginning of program after
  *         reset by HAL_Init() or at any time when clock is configured, by HAL_RCC_ClockConfig().
  * @param  TickPriority: Tick interrupt priority.
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
  RCC_ClkInitTypeDef    clkconfig;
  uint32_t              uwTimclock, uwAPB1Prescaler = 0U;

  uint32_t              uwPrescalerValue = 0U;
  uint32_t              pFLatency;

  HAL_StatusTypeDef     status;

  /* Enable TIM6 clock */
  __HAL_RCC_TIM6_CLK_ENABLE();
  // 使能 TIM6 时钟

  /* Get clock configuration */
  HAL_RCC_GetClockConfig(&clkconfig, &pFLatency);
  // 读出当前 RCC 时钟配置，用于计算 TIM6 的实际输入频率

  /* Get APB1 prescaler */
  uwAPB1Prescaler = clkconfig.APB1CLKDivider;
  // 取 APB1 的分频系数
  /* Compute TIM6 clock */
  if (uwAPB1Prescaler == RCC_HCLK_DIV1)
  // APB1 预分频为 1 时，定时器时钟 = PCLK1
  {
    uwTimclock = HAL_RCC_GetPCLK1Freq();
    // 直接取 PCLK1 频率
  }
  else
  {
    uwTimclock = 2UL * HAL_RCC_GetPCLK1Freq();
    // APB1 预分频不为 1 时，定时器时钟 = 2 × PCLK1 = 84MHz
  }

  /* Compute the prescaler value to have TIM6 counter clock equal to 1MHz */
  uwPrescalerValue = (uint32_t) ((uwTimclock / 1000000U) - 1U);
  // 计算预分频值：让 TIM6 计数频率 = 1MHz，84MHz 时为 84-1

  /* Initialize TIM6 */
  htim6.Instance = TIM6;
  // 选择 TIM6 外设

  /* Initialize TIMx peripheral as follow:
   * Period = [(TIM6CLK/1000) - 1]. to have a (1/1000) s time base.
   * Prescaler = (uwTimclock/1000000 - 1) to have a 1MHz counter clock.
   * ClockDivision = 0
   * Counter direction = Up
   */
  htim6.Init.Period = (1000000U / 1000U) - 1U;
  // 自动重装值 1000-1：1MHz 下计 1000 个数 = 1ms 溢出一次
  htim6.Init.Prescaler = uwPrescalerValue;
  // 写入刚算出的预分频值
  htim6.Init.ClockDivision = 0;
  // 时钟分频 0（不分频）
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  // 向上计数
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  // 关闭自动重装预装载

  status = HAL_TIM_Base_Init(&htim6);
  // 初始化 TIM6 并写寄存器
  if (status == HAL_OK)
  {
    /* Start the TIM time Base generation in interrupt mode */
    status = HAL_TIM_Base_Start_IT(&htim6);
    // 以中断方式启动 TIM6：每 1ms 触发一次更新中断
    if (status == HAL_OK)
    {
    /* Enable the TIM6 global Interrupt */
        HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
        // 使能 TIM6 全局中断（NVIC）
      /* Configure the SysTick IRQ priority */
      if (TickPriority < (1UL << __NVIC_PRIO_BITS))
      // 检查传入的优先级是否在 NVIC 支持的范围内
      {
        /* Configure the TIM IRQ priority */
        HAL_NVIC_SetPriority(TIM6_DAC_IRQn, TickPriority, 0U);
        // 设置 TIM6 中断优先级并写入寄存器
        uwTickPrio = TickPriority;
        // 记录 HAL 时基中断优先级，供 HAL 内部判断当前是否在中断里
      }
      else
      {
        status = HAL_ERROR;
        // 优先级非法，返回错误
      }
    }
  }

 /* Return function status */
  return status;
  // 返回初始化结果（HAL_OK / HAL_ERROR）
}

/**
  * @brief  Suspend Tick increment.
  * @note   Disable the tick increment by disabling TIM6 update interrupt.
  * @param  None
  * @retval None
  */
void HAL_SuspendTick(void)
{
  /* Disable TIM6 update Interrupt */
  __HAL_TIM_DISABLE_IT(&htim6, TIM_IT_UPDATE);
  // 挂起 HAL 时基：关闭 TIM6 更新中断，uwTick 不再递增
}

/**
  * @brief  Resume Tick increment.
  * @note   Enable the tick increment by Enabling TIM6 update interrupt.
  * @param  None
  * @retval None
  */
void HAL_ResumeTick(void)
{
  /* Enable TIM6 Update interrupt */
  __HAL_TIM_ENABLE_IT(&htim6, TIM_IT_UPDATE);
  // 恢复 HAL 时基：重新打开 TIM6 更新中断
}

