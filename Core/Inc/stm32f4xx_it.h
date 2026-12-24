/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.h
  * @brief   This file contains the headers of the interrupt handlers.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __STM32F4xx_IT_H
// 头文件保护宏
#define __STM32F4xx_IT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void NMI_Handler(void);
// 不可屏蔽中断：硬件严重错误时进入
void HardFault_Handler(void);
// 硬错误中断：非法访问/取指错误等
void MemManage_Handler(void);
// 存储器管理错误中断：MPU 越界等
void BusFault_Handler(void);
// 总线错误中断：访问非法地址等
void UsageFault_Handler(void);
// 用法错误中断：未定义指令/非对齐访问等
void DebugMon_Handler(void);
// 调试监视器中断
void TIM6_DAC_IRQHandler(void);
// TIM6 全局中断：HAL 时基（HAL_IncTick）
void TIM3_IRQHandler(void);
// TIM3 全局中断：LVGL 心跳（lv_tick_inc）
void USART1_IRQHandler(void);
// USART1 全局中断：ESP8266 接收（空闲中断/DMA 回调）
void USART2_IRQHandler(void);
// USART2 全局中断：RS485 收发标志处理
void DMA2_Stream2_IRQHandler(void);
// DMA2 Stream2 中断：USART1 接收 DMA
void DMA2_Stream7_IRQHandler(void);
// DMA2 Stream7 中断：USART1 发送 DMA
/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

#ifdef __cplusplus
}
#endif

#endif /* __STM32F4xx_IT_H */
