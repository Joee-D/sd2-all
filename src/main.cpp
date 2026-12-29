// ============================================================
//  SD2 小电视多功能固件
//
//  硬件: ESP8266(ESP-12F) + 1.3" ST7789 240x240 (无CS)
//  功能: DeepSeek 余额 / 时钟 / OpenWrt 流量
//  在 config.h 中选择 SD2_ACTIVE_FEATURE 后重新编译上传。
// ============================================================

#include <Arduino.h>

#include "config.h"
#include "features/Features.h"

// 保持普通全局变量，确保三个功能都进入同一个固件；功能逻辑仍只在
// 当前配置项上执行。DeepSeek 的 TLS 客户端采用懒加载，未启用时不会
// 长期占用证书和连接对象。
uint8_t sd2ActiveFeature = SD2_ACTIVE_FEATURE;

static uint32_t pollIntervalFor(uint8_t feature) {
    switch (feature) {
    case SD2_FEATURE_DEEPSEEK:
        return DEEPSEEK_POLL_INTERVAL_MS;
    case SD2_FEATURE_TRAFFIC:
        return OPENWRT_POLL_INTERVAL_MS;
    default:
        return 0;
    }
}

sd2::App app(pollIntervalFor(sd2ActiveFeature),
             SLEEP_START_HOUR, SLEEP_END_HOUR);

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(200);
    Serial.println();

    switch (sd2ActiveFeature) {
    case SD2_FEATURE_CLOCK:
        Serial.println("SD2 multifunction firmware: clock");
        configureClock(app);
        break;
    case SD2_FEATURE_TRAFFIC:
        Serial.println("SD2 multifunction firmware: OpenWrt traffic");
        configureOpenWrtTraffic(app);
        break;
    case SD2_FEATURE_DEEPSEEK:
    default:
        // 非法配置回退到项目默认功能
        sd2ActiveFeature = SD2_FEATURE_DEEPSEEK;
        Serial.println("SD2 multifunction firmware: DeepSeek balance");
        configureDeepSeek(app);
        break;
    }

    // 时钟先显示启动页再开背光，可避免上电残留画面
    app.begin(WIFI_SSID, WIFI_PASSWORD, BRIGHTNESS,
              TZ_OFFSET_SEC, NTP_SERVER,
              sd2ActiveFeature == SD2_FEATURE_CLOCK);
}

void loop() {
    app.loop();
}
