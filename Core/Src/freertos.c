/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
// FreeRTOS 核心头文件：任务、队列、信号量等基础类型
#include "task.h"
// FreeRTOS 任务 API 头文件
#include "main.h"
// 工程主头文件：Error_Handler 声明等

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "cmsis_os.h"
// CMSIS-RTOS2 封装层：osThreadNew / osDelay 等
#include "Taskhandel.h"
// 任务函数声明与全局变量（队列、互斥锁、状态标志）
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
/*
 * 说明：任务入口 StartDefaultTask 在 main.c 中（CubeMX 生成位置），
 * 它在调度器启动后创建 UI / Modbus / AT / MQTT / Dog_task 五个任务并删除自己。
 * 这里保留给后续新增应用任务使用。
 */
/* USER CODE END Application */
// 本文件只作占位：任务函数都在 code/Taskhandel.c，任务创建在 main.c 的 StartDefaultTask() 里
