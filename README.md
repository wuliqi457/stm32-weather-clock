# 基于 STM32F407 的智能天气时钟

一个基于 **STM32F407** 的裸机智能天气时钟：使用 ST7789 彩色屏幕、AHT20 温湿度传感器和 ESP32-C3（AT 固件）WiFi 模块，实现**实时时间显示、SNTP 网络校时、室内温湿度采集、室外天气获取**。

> 纯手写裸机代码，不依赖 RTOS；主循环 + 时间片轮询，外设驱动、页面显示、网络模块分层清晰，适合作为 STM32 综合项目学习参考。

## 预览

> 图片待上传，把路径换成你自己仓库里的图片即可。

![主界面](docs/images/main.jpg)
![开机欢迎页](docs/images/welcome.jpg)
![WiFi 连接页](docs/images/wifi.jpg)
![硬件实物](docs/images/board.jpg)

## 功能特性

- **时间显示**：片内 RTC 实时时钟，屏幕自动刷新 HH:MM，秒冒号随秒数闪烁
- **SNTP 网络校时**：通过 ESP-AT `AT+CIPSNTPTIME?` 获取网络时间并写入 RTC
- **室内温湿度**：AHT20 经 I2C 采集温湿度，3 秒刷新一次
- **室外天气**：通过心知天气接口获取实时室外温度与天气码
- **天气图标**：按天气码显示晴天 / 多云 / 雷雨 / 雨天 / 未知图标
- **多页面**：开机欢迎页 → WiFi 连接页 → 主界面，初始化失败进入错误页
- **显示屏驱动**：ST7789 240×320，SPI2 驱动，支持刷色、位图、ASCII 与汉字点阵
- **字体系统**：内置 16/18/24/32/48 点阵字库，支持中英文混排
- **外设驱动**：RTC、SysTick、USART1/2、SPI2、I2C2 均自行封装

## 硬件清单

| 器件 | 型号 / 说明 |
|---|---|
| 主控 | STM32F407VET6（Cortex-M4 @168MHz，512KB Flash，128KB SRAM + 64KB CCM） |
| 显示屏 | ST7789 240×320 彩色 TFT（SPI） |
| 温湿度 | AHT20（I2C，地址 0x70） |
| WiFi | ESP32-C3，刷 AT 固件 |
| 时钟 | 32.768kHz LSE 晶振（RTC） |
| 调试 | USART1 日志输出 |

### 引脚连接

| 功能 | 外设 | 引脚 |
|---|---|---|
| 屏幕 | SPI2 | SCK=PB13, MISO=PC2, MOSI=PC3 |
| 屏幕控制 | GPIO | CS=PE2, RESET=PE3, DC=PE4, BL=PE5 |
| AHT20 | I2C2 | SCL=PB10, SDA=PB11 |
| ESP-AT | USART2 | TX=PA2, RX=PA3, 115200 |
| 调试串口 | USART1 | TX=PA9, RX=PA10, 115200 |

## 目录结构

```
裸机版本/
├── app/                 应用层
│   ├── main.c           入口：初始化 → 欢迎页 → WiFi → 主界面 → 主循环
│   ├── board.c          板级初始化（时钟、LSE/RTC 时钟源、外设）
│   ├── myloop.c         主循环任务（时间同步/刷新、WiFi、温湿度、天气）
│   ├── wifi.c           WiFi 初始化与连接等待
│   ├── wifi_cfg.h       WiFi 账号与天气 API 配置
│   ├── page/            页面（欢迎/连接/主界面/错误页）
│   ├── font/            点阵字库（16/18/24/32/48 及 map_ 列扫描字库）
│   ├── image/           位图资源（开机图、天气图标、界面底板等）
│   └── weather/         天气数据结构
├── driver/              驱动层
│   ├── ST7789/          ST7789 SPI 屏幕驱动
│   ├── aht20/           AHT20 I2C 温湿度驱动
│   ├── ESP_AT/          ESP-AT 指令封装与解析（WiFi、SNTP、HTTP）
│   ├── rtc/             片内 RTC 驱动
│   ├── console/         USART1 调试串口
│   ├── cpu_tick/        SysTick 1ms 时基
│   └── parse/           解析测试代码（未加入工程）
├── firmware/            STM32F4 CMSIS 与标准外设库
└── mdk/                 Keil MDK 工程（temple.uvprojx）
```

## 运行流程

1. `bord_lowlevel_init()`：使能外设时钟，配置 LSE（失败回退 LSI）作为 RTC 时钟源
2. `bord_init()`：SysTick、调试串口、RTC、ST7789 初始化，检测 AHT20
3. 显示欢迎页 → `wifi_init()` 初始化 ESP-AT 与 SNTP → WiFi 连接页 → 连接路由器
4. 显示主界面，进入 `main_loop()` 循环：

| 任务 | 周期 | 说明 |
|---|---|---|
| `time_sync()` | 1s | 通过 ESP-AT 获取 SNTP 时间并写入 RTC |
| `wifi_updatte()` | 10s | 检测 WiFi 连接状态 |
| `time_update()` | 1s | 读取 RTC，时间/日期变化时重绘 |
| `inner_update()` | 3s | 读取 AHT20 温湿度并刷新 |
| `outdoor_update()` | 1min | 通过心知天气接口获取室外天气并刷新 |

## 配置与使用

1. 用 Keil MDK 打开 `mdk/temple.uvprojx` 编译下载（需 Keil.STM32F4xx_DFP 2.13.0）
2. 修改 `app/wifi_cfg.h` 里的 WiFi 名称、密码和心知天气 API Key
3. ESP32-C3 需预先刷好 AT 固件，与 STM32 的 USART2 交叉连接 TX/RX
4. 上电后 USART1 输出初始化、WiFi 连接和 SNTP 同步日志

## 注意事项

- `app/wifi_cfg.h` 中是占位符（`YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD` / `YOUR_API_KEY`），使用前请替换成自己的 WiFi 信息和心知天气 API Key
- `driver/parse/parse.c` 含测试用 `main()`，未加入 Keil 工程
- 工程内所有 `.c/.h` 已去掉注释（裸机版本）

## 致谢

- 心知天气（Seniverse）提供天气数据接口
- STM32F4 标准外设库
