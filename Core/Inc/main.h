/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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
#ifndef __MAIN_H
// 头文件保护宏：防止 main.h 被重复包含
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
// 包含 STM32F4 的 HAL 库总头文件（所有外设类型与 API 都来自这里）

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
void Error_Handler(void);
// 错误处理函数：任何初始化失败都会进这个死循环，方便调试时定位

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define KEY_Pin GPIO_PIN_0
// 按键 KEY：PA0，输入，按下为低电平
#define KEY_GPIO_Port GPIOA
// KEY 所在端口：GPIOA（HAL_GPIO_ReadPin 时与 KEY_Pin 配对使用）
#define LED1_Pin GPIO_PIN_12
// 板载 LED1：PD12，推挽输出，低电平点亮
#define LED1_GPIO_Port GPIOD
// LED1 所在端口：GPIOD
#define LED2_Pin GPIO_PIN_13
// 板载 LED2：PD13，推挽输出，低电平点亮
#define LED2_GPIO_Port GPIOD
// LED2 所在端口：GPIOD
#define RS485_DE_Pin GPIO_PIN_0
// RS485 收发方向控制脚：PB0，高=发送，低=接收
#define RS485_DE_GPIO_Port GPIOB
// RS485_DE 所在端口：GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
