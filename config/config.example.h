#pragma once

// ============================================================
//  SD2 小电视多功能固件 - 用户配置模板
//  使用方法：复制本文件为 config/config.h 后填写你的配置
//    cp config/config.example.h config/config.h
//  config.h 已在 .gitignore 中，不会被提交到仓库
// ============================================================

// ---- 当前功能 ----
// 修改下一行，重新编译并上传后即可切换屏幕功能。
#define SD2_FEATURE_DEEPSEEK 0
#define SD2_FEATURE_CLOCK    1
#define SD2_FEATURE_TRAFFIC  2

const uint8_t SD2_ACTIVE_FEATURE = SD2_FEATURE_DEEPSEEK;

// ---- WiFi ----
const char WIFI_SSID[] = "your-wifi-ssid";
const char WIFI_PASSWORD[] = "your-wifi-password";

// ---- DeepSeek 余额 ----
// 在 https://platform.deepseek.com/api_keys 创建，以 sk- 开头
const char DEEPSEEK_API_KEY[] = "sk-your-deepseek-api-key";
const uint32_t DEEPSEEK_POLL_INTERVAL_MS = 5UL * 60UL * 1000UL;

// ---- OpenWrt 网速监视器 ----
// 路由器需要先安装本工程 router/traffic 脚本，详见 README
const char ROUTER_HOST[] = "192.168.1.1";
const uint16_t ROUTER_PORT = 80;
const uint32_t OPENWRT_POLL_INTERVAL_MS = 1000;
const uint16_t CHART_POINTS = 60;

// ---- HTTPS 证书校验 ----
// 1 = 校验证书（默认），0 = 跳过证书校验（仅应急，不推荐）
#define VERIFY_TLS_CERT 1

// ---- NTP 时间同步 ----
// ESP8266 无 RTC；时钟、休眠和 HTTPS 证书校验都依赖 NTP
#define NTP_SERVER "ntp.aliyun.com"
#define TZ_OFFSET_SEC (8UL * 3600UL)

// ---- 定时休眠 ----
// 默认 00:00-07:00 关闭显示并停止获取数据，到点自动唤醒
// 两个都设为 -1 表示不启用休眠
const int SLEEP_START_HOUR = 0;
const int SLEEP_END_HOUR = 7;

// ---- 屏幕背光 ----
// 背光引脚(GPIO5/D1)与反相 PWM 为 SD2 固定硬件，已固化在公共库
// 0~1023，数值越大越亮
#define BRIGHTNESS 800

// ---- 串口 ----
#define SERIAL_BAUD 921600
