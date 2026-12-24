# STM32F407 温湿度网关

基于普中 PRECHIN F407 V2.1 核心板的 FreeRTOS 学习项目。STM32 通过 RS485 / Modbus RTU 读取 KTH2-R30 温湿度，在 SPI 触摸屏显示，并通过 ESP-01S 将数据发布到巴法云。屏幕底部的「在线」表示 MQTT 连接已获服务器确认。

```mermaid
flowchart LR
    S["KTH2-R30"] <-->|"RS485 / Modbus RTU"| R["BY-TTL-485"]
    R <-->|"USART2"| M["STM32F407 · FreeRTOS"]
    M <-->|"SPI1"| L["2.8 英寸屏幕与触摸"]
    M <-->|"USART1"| E["ESP-01S"]
    E -->|"Wi-Fi / MQTT"| C["巴法云"]
```

## 实机验证

- STM32 可通过 USB DFU 烧录。诊断版曾在板载串口输出启动日志与每秒心跳。
- KMRTM28028-SPI 屏幕显示和触摸已上板验证。
- KTH2-R30 已在整机通过 Modbus 读到实际温湿度，例如 **23.7 °C / 62.9 %RH**。
- ESP-01S 已在 USB 底座上通过 AT 指令验证 Wi-Fi 接入和巴法云 MQTT 连接确认。MQTT 版已烧录并校验，整机端到云端的连续上报仍待实机复核。
- 当前配置仅启用温湿度，光照和外置 Flash 缓存均关闭。板载 Flash 的接线和容量需按实物核对后再适配。

## 接线速查

| 模块 | 接线 |
| --- | --- |
| KMRTM28028-SPI | SCK → PA5，SDI → PA7，D/C → PB7，RESET → PA11，CS → PB6。触摸 T_CLK 共用 PA5，T_DIN 共用 PA7，T_OUT → PA6，T_CS → PB10 |
| 背光及屏幕供电 | 按 14 针屏幕规格，VCC/GND 接 3.3V/GND。LED 可接 3.3V 常亮，也可在确认模块支持后接 PA8 由程序控制 |
| BY-TTL-485 | 按该转接板背面箭头，PA2 → 板上 TX，PA3 ← 板上 RX，VCC 接 3.3V，共地。此模块的方向自动切换 |
| KTH2-R30 | A/B 接收发器的 A+/B−，按所用变送器规格单独接 DC 8–28V 到 V+/V−。当前参数为从机 01、9600、8N1，读保持寄存器 0x0300、0x0301 |
| ESP-01S | PA9 → ESP RX，PA10 ← ESP TX。使用独立稳压 3.3V（建议至少 500 mA）并与核心板共地。在 PRECHIN 板上接 ESP 前，断电拔下将 PA9/PA10 接到板载 CH340 的两颗串口跳线帽 |

这里的 PA、PB 是 MCU 信号名。实际排针位置和不同模块的电源需求以丝印和资料为准。

## 编译和烧录

1. 用 STM32CubeIDE 导入已有工程，选择本目录，工具链使用 GNU Tools for STM32。已用 CubeIDE 2.2.0 / GNU Tools 14.3.rel1 验证 Debug 构建。
2. 在巴法云 MQTT 控制台创建主题 `stm32`。在本地新建 `ESP8266/gateway_local.h`，填入自己的 2.4 GHz Wi-Fi 和用户私钥。这个文件已被 Git 忽略。

   ```c
   #pragma once
   #define WIFI_SSID "YOUR_2_4_GHZ_SSID"
   #define WIFI_PASS "YOUR_WIFI_PASSWORD"
   #define BEMFA_UID "YOUR_BEMFA_USER_KEY"
   ```

3. 选择 **Project → Build Project**，获取 `Debug/FreeRTOS_Lesson01.elf`。工程未配置 Wi-Fi 或 UID 时，本地温湿度采集和显示仍可运行。
4. USB DFU 烧录时，将 BOOT0 设为高、BOOT1 设为低，连接 **USB-Slave**。若屏幕 RESET 占用 PA11，烧录时临时断开该线。通过 STM32CubeProgrammer 写入并校验后，将 BOOT0 恢复为低，再复位进入应用。
5. 运行时 ESP-01S 使用现有工程的 MQTT 3.1.1 配置，目标为 `bemfa.com:9501`。主题收到的数据形如 `{"temperature":23.7,"shidu":62.9}`。当前使用 MQTT 明文端口，适用于实验联调。

## 代码入口

| 文件或目录 | 用途 |
| --- | --- |
| `FreeRTOS_Lesson01.ioc` | CubeMX 的时钟、引脚和外设配置 |
| `Core/Src/main.c` | 外设初始化、启动调度器、创建应用任务 |
| `Core/Inc/gateway_diagnostics.h` | 串口诊断、光照传感器和外置 Flash 开关 |
| `model/modbus.c` | 请求与应答校验、温湿度换算、队列分发 |
| `code/Taskhandel.c` | UI、Modbus、MQTT 和看门狗任务 |
| `ESP8266/` | AT 接收、网络连接、MQTT 发布与心跳 |
| `Lvgl/LVGL_myGUI/` | LVGL 界面实现 |
| `SPI_Flash/` | 外置 NOR 日志及补传缓存代码 |

启用串口诊断时，`USART1` 用于输出 115200、8N1 日志，ESP8266 应断开。启用 MQTT 时，该串口归 ESP-01S 使用。第三方组件保留各自的版本声明和许可文件。
