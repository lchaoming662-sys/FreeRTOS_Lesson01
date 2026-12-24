/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
// 主头文件：包含芯片型号宏、全部引脚宏定义、Error_Handler 声明
#include "cmsis_os.h"
// CMSIS-RTOS2 封装层：提供 osThreadNew / osKernelInitialize / osKernelStart 等接口
#include "dma.h"
// DMA 初始化声明（USART1 的 RX/TX 走 DMA2）
#include "iwdg.h"
// 独立看门狗 IWDG 初始化声明
#include "spi.h"
// SPI1（LCD+触摸）/ SPI2（EN25Q64 Flash）初始化声明
#include "tim.h"
// TIM3 初始化声明（给 LVGL 提供 1ms 心跳）
#include "usart.h"
// USART1（ESP8266）/ USART2（RS485）初始化声明
#include "gpio.h"
// GPIO 初始化声明

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
// LCD 显示驱动：LCD_Init / LCD_Fill 等
#include "touch.h"
// 触摸屏驱动：XPT2046 读取与坐标换算
#include "stdio.h"
// 标准输入输出：snprintf 等格式化函数
#include "string.h"
// 字符串处理：memcpy / memset / strstr 等
#include "lvgl.h"
// LVGL 图形库总入口
#include "lv_port_disp.h"
// LVGL 显示移植层：把 LVGL 的刷新回调接到 LCD
#include "lv_port_indev.h"
// LVGL 输入移植层：把触摸读数喂给 LVGL
#include "page_main.h"
// 界面页面：创建三张数据卡片、状态栏和日志页
#include "modbus.h"
// Modbus RTU 主机：读温湿度、光照传感器
#include "command.h"
// 命令/数据打包相关接口
#include "ESP_at.h"
// ESP8266 AT 指令封装：连 WiFi、建 TCP、发数据
#include "libemqtt.h"
// MQTT 协议报文封装（CONNECT / SUBSCRIBE / PUBLISH / PING）
#include "pal.h"
// 平台适配参数：WiFi 名称密码、巴法云服务器与主题
#include "Taskhandel.h"
// 任务函数声明与跨任务共享的全局变量（队列、锁、状态标志）
#include "queue.h"
// FreeRTOS 队列 API
#include "semphr.h"
// FreeRTOS 信号量/互斥锁 API
#include "bsp_flash.h"
// SPI Flash 底层驱动：读 ID、擦除、读写扇区
#include "flash.h"
#include "gateway_diagnostics.h"
// Flash 上层：日志分区与断网缓存分区管理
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
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
// 默认任务句柄（由 CubeMX 生成，实际只负责创建应用任务）
const osThreadAttr_t defaultTask_attributes = {
    // 默认任务属性：名字 defaultTask、栈 128 字（512 字节）、优先级 Normal
    // .name       调试器里显示的线程名
    // .stack_size 单位是字（4 字节），128 字 = 512 字节
    // .priority   任务优先级，数值越大优先级越高
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* USER CODE BEGIN PV */
extern QueueHandle_t data_queue;
// 数据队列：Modbus 任务写、UI 任务读（长度 1，只保留最新一条）
extern SemaphoreHandle_t uart1_mutex;
// USART1 互斥锁：AT 任务、MQTT 任务、心跳共用 ESP8266 串口，必须互斥
extern QueueHandle_t lvgl_data_queue;
// LVGL 数据队列：Modbus 任务写、UI 任务读（与 data_queue 分开，避免互相抢数据）
extern SemaphoreHandle_t flash_mutex;
// Flash 互斥锁：日志写和缓存写都在 Flash 上，必须串行

/* ESP8266(USART1) DMA 接收缓冲：空闲中断回调里把它写进环形缓冲区 */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
// 系统时钟配置函数：HSE 8MHz -> PLL -> SYSCLK 168MHz
void StartDefaultTask(void *argument);
// 默认任务入口：创建 5 个应用任务后删除自己

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#if GATEWAY_SERIAL_DIAGNOSTICS
static void Diagnostic_Write(const char *message)
{
  HAL_UART_Transmit(&huart1, (const uint8_t *)message, strlen(message), 50);
}

static void Diagnostic_Heartbeat(void *argument)
{
  (void)argument;
  TickType_t next = xTaskGetTickCount();
  unsigned long seconds = 0;

  for (;;)
  {
    vTaskDelayUntil(&next, pdMS_TO_TICKS(1000));
    char message[40];
    int length = snprintf(message, sizeof(message), "HEARTBEAT %lu s\r\n", ++seconds);
    if (length > 0 && (size_t)length < sizeof(message)) {
      xSemaphoreTake(uart1_mutex, portMAX_DELAY);
      Diagnostic_Write(message);
      xSemaphoreGive(uart1_mutex);
    }
  }
}
#endif

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  // HAL 初始化：复位外设、初始化 Flash 接口和 HAL 时基（时基用 TIM6，见 stm32f4xx_hal_timebase_tim.c）

  /* USER CODE BEGIN Init */
#if GATEWAY_SERIAL_DIAGNOSTICS
  MX_DMA_Init();
  MX_USART1_UART_Init();
  Diagnostic_Write("BOOT: HSI console ready\r\n");
#endif

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();
  // 配置系统时钟：168MHz 主频，见下方 SystemClock_Config()

  /* USER CODE BEGIN SysInit */
#if GATEWAY_SERIAL_DIAGNOSTICS
  MX_USART1_UART_Init(); /* Update BRR for the new APB2 clock. */
  Diagnostic_Write("BOOT: system clock ready\r\n");
#endif

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  // GPIO 初始化：打开各端口时钟，设置引脚方向和上电初始电平
  MX_DMA_Init();
  // DMA 初始化：使能 DMA2 时钟，设置 Stream2/Stream7 优先级
  MX_SPI1_Init();
  // SPI1 初始化：接 LCD（ILI9341）和触摸（XPT2046），1.3125MHz
  MX_USART2_UART_Init();
  // USART2 初始化：接 RS485 收发器，9600 波特率
  MX_TIM3_Init();
  // TIM3 初始化：1ms 周期中断，给 LVGL 提供 tick
  MX_USART1_UART_Init();
  // USART1 初始化：接 ESP8266，115200 波特率，RX/TX 走 DMA
  MX_SPI2_Init();
  // SPI2 初始化：接板载 EN25Q64（8MB SPI Flash），656.25kHz
  MX_IWDG_Init();
  // IWDG 初始化：LSI 32kHz / 256 = 125Hz，重装 2500 -> 20s 溢出
  /* USER CODE BEGIN 2 */
#if GATEWAY_SERIAL_DIAGNOSTICS
  Diagnostic_Write("BOOT: peripherals ready\r\n");
#elif GATEWAY_EXTERNAL_FLASH_ENABLED
  SPI_FLASH_Init();
  FlashCache_Init();
#endif
  if (HAL_TIM_Base_Start_IT(&htim3) != HAL_OK) Error_Handler();
  RS485_RX;                             /* RS485 默认接收态 */
  // RS485 收发器默认处于接收态（PB0=DE 低电平），否则会一直占着总线发不出数据

  /* ESP8266 数据走 USART1 DMA + 空闲中断，收到后进环形缓冲区 */
#if !GATEWAY_SERIAL_DIAGNOSTICS
  ESP_RxStart();
#endif
  // 启动 ESP8266 串口接收：USART1 的 DMA + 空闲中断 + 环形缓冲区

  /* 队列长度 1 + 覆盖写：永远只保留最新一条采集数据 */
  data_queue      = xQueueCreate(1, sizeof(Data_t));
  // 创建数据队列：长度 1、元素大小 sizeof(Data_t)，配合覆盖写保证只留最新数据
  lvgl_data_queue = xQueueCreate(1, sizeof(Data_t));
  // 创建给 LVGL 用的数据队列：同样长度 1，UI 任务从这里取数刷新界面

  uart1_mutex = xSemaphoreCreateMutex();   /* ESP8266 串口互斥锁：AT/MQTT/心跳共用 USART1 */
  // 创建 USART1 互斥锁：同一时刻只允许一个任务操作 ESP8266 串口
  flash_mutex = xSemaphoreCreateMutex();   /* Flash 互斥锁 */
  // 创建 Flash 互斥锁：日志任务和 MQTT 补传任务不能同时写 Flash

  if (data_queue == NULL || lvgl_data_queue == NULL ||
      uart1_mutex == NULL || flash_mutex == NULL)
    Error_Handler();
    // 队列或互斥锁创建失败说明 FreeRTOS 堆不够，直接进错误死循环
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  // 初始化 RTOS 内核：初始化任务就绪列表、空闲任务等内部结构

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);
  // 创建默认任务：调度器启动后它第一个运行，负责创建 5 个应用任务

  /* USER CODE BEGIN RTOS_THREADS */
  if (defaultTaskHandle == NULL)
    Error_Handler();
#if GATEWAY_SERIAL_DIAGNOSTICS
  Diagnostic_Write("BOOT: starting FreeRTOS\r\n");
#endif
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();
  // 启动调度器：开始任务切换，正常情况下不会返回

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  Error_Handler();
  // 调度器若返回说明启动失败，进错误死循环
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  // 使能 PWR 时钟，才能配置电压调节器
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  // 设置电压调节等级为 SCALE1：168MHz 主频必须用最高性能档

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  *
  * F407 @168MHz，外部晶振 HSE = 8MHz：
  *   VCO输入 = 8MHz / PLLM(8)      = 1MHz
  *   VCO输出 = 1MHz * PLLN(336)    = 336MHz
  *   SYSCLK  = 336MHz / PLLP(2)    = 168MHz
  *   USB/SDIO= 336MHz / PLLQ(7)    = 48MHz
  *   AHB  = 168MHz
  *   APB1 = 168MHz / 4 = 42MHz  -> TIM3 定时器时钟 84MHz
  *   APB2 = 168MHz / 2 = 84MHz  -> SPI1 / USART1 时钟 84MHz
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  // 时钟源选择外部高速晶振 HSE（板载 8MHz）
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  // 打开 HSE 晶振
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  // 打开 PLL（锁相环）
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  // PLL 的输入时钟选 HSE
  RCC_OscInitStruct.PLL.PLLM = 8;
  // PLLM = 8：8MHz / 8 = 1MHz，作为 PLL 的基准输入
  RCC_OscInitStruct.PLL.PLLN = 336;
  // PLLN = 336：1MHz * 336 = 336MHz，作为 VCO 输出
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  // PLLP = 2：336MHz / 2 = 168MHz，得到 SYSCLK
  RCC_OscInitStruct.PLL.PLLQ = 7;
  // PLLQ = 7：336MHz / 7 = 48MHz，供 USB/SDIO 等使用
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  // 把振荡器配置写进 RCC 并等待 HSE 和 PLL 稳定锁定
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
                              // 要配置的时钟类型：HCLK、SYSCLK、PCLK1（APB1）、PCLK2（APB2）
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  // SYSCLK 的来源选 PLL
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  // AHB 不分频：HCLK = 168MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  // APB1 四分频：PCLK1 = 42MHz，挂在其上的 TIM3 定时器时钟为 84MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
  // APB2 二分频：PCLK2 = 84MHz，SPI1、USART1 都挂在这条总线上

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  // 写入时钟配置并设置 Flash 等待周期为 5（168MHz 下必须）
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  *         defaultTask 只是"任务孵化器"：调度器启动后由它创建 5 个应用任务，
  *         然后删除自己，把栈还给堆。
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  extern TickType_t power_tick;
  extern TickType_t idle_tick;
  extern uint8_t lcd_bl_en;

  (void)argument;

  /*
   * 任务划分（与参考工程一致）：
   *   UI     (1024 字 = 4KB 栈, AboveNormal)  LCD/触摸/LVGL 初始化 + 界面刷新
   *   Modbus (512 字, Normal+1)                RS485 轮询温湿度/光照 -> 覆盖写 data_queue
   *   AT     (512 字, Normal)                  ESP8266 AT 连 WiFi/TCP/MQTT + 心跳/重连
   *   MQTT   (512 字, Normal)                  在线发实时数据/补传 Flash 缓存；离线写 Flash
   *   Dog    (512 字, AboveNormal+2)           每 3s 喂 IWDG（20s 溢出）
   *
   * 注意：xTaskCreate 的栈深度单位是"字"(4 字节)，不是字节。
   */
  if (xTaskCreate(UI, "UITask", 1024, NULL, osPriorityAboveNormal, NULL) != pdPASS ||
      xTaskCreate(Modbus, "SensorTask", 512, NULL, osPriorityNormal + 1, NULL) != pdPASS ||
#if GATEWAY_SERIAL_DIAGNOSTICS
      xTaskCreate(Diagnostic_Heartbeat, "Heartbeat", 512, NULL, osPriorityAboveNormal + 1, NULL) != pdPASS ||
#else
      xTaskCreate(AT, "NetworkTask", 512, NULL, osPriorityNormal, NULL) != pdPASS ||
      xTaskCreate(MQTT, "MQTTTask", 512, NULL, osPriorityNormal, NULL) != pdPASS ||
#endif
      xTaskCreate(Dog_task, "Dog_task", 512, NULL, osPriorityAboveNormal + 2, NULL) != pdPASS)
    Error_Handler();
    // 一次性创建 5 个应用任务，任何一个创建失败（FreeRTOS 堆不够）就进错误死循环：
    //   UI     (1024 字 = 4KB 栈, AboveNormal)   LCD/触摸/LVGL 初始化 + 界面刷新
    //   Modbus (512 字 = 2KB 栈, Normal+1)       RS485 轮询温湿度/光照 -> 覆盖写 data_queue
    //   AT     (512 字 = 2KB 栈, Normal)         ESP8266 连 WiFi/TCP/MQTT + 心跳/重连
    //   MQTT   (512 字 = 2KB 栈, Normal)         在线发实时数据 / 补传 Flash 缓存；离线写 Flash
    //   Dog    (512 字 = 2KB 栈, AboveNormal+2)  每 3s 喂 IWDG（20s 溢出）
    //   注意：xTaskCreate 的栈深度单位是“字”(4 字节)，不是字节。

  power_tick = xTaskGetTickCount();
  // 记录上电时刻：用于计算开机运行时长和屏幕超时关背光
  idle_tick  = xTaskGetTickCount();
  // 记录空闲起点：用于检测无操作超时
  lcd_bl_en  = 1;
  // 打开 LCD 背光（PA8）

#if GATEWAY_SERIAL_DIAGNOSTICS
  xSemaphoreTake(uart1_mutex, portMAX_DELAY);
  Diagnostic_Write("BOOT OK: FreeRTOS tasks created\r\n");
  xSemaphoreGive(uart1_mutex);
#endif
  vTaskDelete(NULL);      /* 创建完成，删除自身 */
  // 默认任务使命完成，删除自身释放栈内存

  /* 不会执行到这里 */
  // 下面这段不会执行，只是保留一个安全出口
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  *         HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  *         a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */
  if (htim->Instance == TIM3)
  // TIM3 中断回调：每 1ms 进来一次
  {
    lv_tick_inc(1);        /* LVGL 心跳：TIM3 每 1ms 进一次中断 */
    // 给 LVGL 的系统节拍加 1ms，LVGL 的定时器/动画全靠它计时
  }
  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  // TIM6 中断回调：HAL 时基
  {
    HAL_IncTick();
    // HAL_IncTick()：让 HAL_Delay/HAL_GetTick 的 uwTick 加 1
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  // 关中断，防止看门狗或中断再打断
  while (1)
  // 死循环等待看门狗复位（20s）
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
