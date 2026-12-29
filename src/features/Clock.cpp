// ============================================================
//  SD2 小电视 · 时钟
//
//  硬件: ESP8266(ESP-12F) + 1.3" ST7789 240x240 (无CS)
//  参考: https://github.com/Jason6111/sd2
//
//  公共基础功能来自 src/common（WiFi/NTP/休眠/背光）
//  显示: 七段大时间 HH:MM:SS + 年月日 + 星期
//  界面风格与 sd2-deepseek-balance 保持一致
// ============================================================

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <time.h>
#include <TFT_eSPI.h>
#include <SD2Common.h>
#include <Sd2App.h>

#include "Features.h"
#include "config.h"

extern sd2::App app;

namespace {

TFT_eSPI &tft = app.tft;
static sd2::SleepScheduler &sleepSched = app.sleep;
static bool &bootDone = app.bootDone;
static bool &ntpDone = app.ntpDone;

// Font7 时间布局常量: "HH:MM:SS" 固定宽度 = 6*32 + 2*12 = 216
#define TIME_X0 12

// ---------- 状态 ----------
static bool mainPageShown = false; // 主页面是否已展示（整帧出现）
static int lastDayKey = -1;
static char lastTime[16] = ""; // 已绘制的时间串（用于增量刷新）

// ---------- 界面工具 ----------
void drawText(int x, int y, const String &s, uint16_t color) {
    tft.setTextFont(2);
    tft.setTextSize(1);
    tft.setTextColor(color);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(s, x, y);
}

// ---------- 启动页 ----------
void drawBootPage(bool fail) {
    tft.startWrite();
    tft.fillScreen(C_BG);
    tft.setTextFont(2);
    tft.setTextSize(2);
    tft.setTextColor(C_WHITE);
    const char *title = "SD2 Clock";
    tft.drawString(title, (240 - tft.textWidth(title)) / 2, 88);
    const char *hint = fail ? "WiFi failed, retrying..." : "Connecting WiFi...";
    tft.setTextSize(1);
    tft.setTextColor(fail ? C_RED : C_LABEL);
    tft.drawString(hint, (240 - tft.textWidth(hint)) / 2, 132);
    tft.endWrite();
}

// ---------- 主页面 ----------
void drawTime(const struct tm &tmv) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", tmv.tm_hour, tmv.tm_min, tmv.tm_sec);

    tft.startWrite();

    if (!ntpDone) {
        if (strcmp(lastTime, "--:--:--") == 0) { tft.endWrite(); return; } // 已显示占位
        tft.fillRect(0, 32, 240, 72, C_BG);
        drawText((240 - tft.textWidth("--:--:--")) / 2, 46, "--:--:--", C_LABEL);
        strcpy(lastTime, "--:--:--");
        tft.endWrite();
        return;
    }

    if (lastTime[0] == 0) {
        // 首次显示真实时间：整体绘制一次
        tft.fillRect(0, 32, 240, 72, C_BG);
        tft.setTextFont(7); // 48px 七段数码管
        tft.setTextSize(1);
        tft.setTextColor(C_WHITE);
        tft.drawString(buf, TIME_X0, 40);
        strcpy(lastTime, buf);
        tft.endWrite();
        return;
    }

    // 逐位更新变化的数字（HH:MM:SS 中数字在字符串下标 0,1,3,4,6,7）
    static const int DIGIT_IDX[6] = {0, 1, 3, 4, 6, 7};
    tft.setTextFont(7);
    tft.setTextSize(1);
    tft.setTextColor(C_WHITE);
    for (int i = 0; i < 6; i++) {
        if (buf[DIGIT_IDX[i]] != lastTime[DIGIT_IDX[i]]) {
            int x = TIME_X0 + i * 32 + (i / 2) * 12; // 数字宽32, 冒号宽12
            tft.fillRect(x, 40, 32, 48, C_BG);
            char c[2] = {buf[DIGIT_IDX[i]], 0};
            tft.drawString(c, x, 40);
        }
    }
    strcpy(lastTime, buf);
    tft.endWrite();
}

void drawDate(const struct tm &tmv) {
    // 日期卡片（deepseek 表格同款）
    tft.fillRoundRect(12, 124, 216, 88, 12, C_CARD);
    tft.drawRoundRect(12, 124, 216, 88, 12, C_BORDER);

    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
    tft.setTextFont(2);
    tft.setTextSize(2);
    tft.setTextColor(C_WHITE);
    tft.drawString(buf, (240 - tft.textWidth(buf)) / 2, 140);

    // 分隔线
    tft.drawFastHLine(60, 178, 120, C_BORDER);

    // 星期：FreeSansBold 粗体 + accent 色，居中
    static const char *wd[] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                               "Thursday", "Friday", "Saturday"};
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.setTextSize(1);
    tft.setTextColor(C_ACCENT);
    tft.drawString(wd[tmv.tm_wday], (240 - tft.textWidth(wd[tmv.tm_wday])) / 2, 186);
}

void drawMainPage() {
    mainPageShown = true;
    tft.startWrite();
    tft.fillScreen(C_BG);
    lastTime[0] = 0; // 整屏清空后强制整串重绘（含冒号）
    time_t now = time(nullptr);
    if (now > 0) {
        struct tm tmv;
        localtime_r(&now, &tmv);
        drawTime(tmv);
        drawDate(tmv);
        lastDayKey = (tmv.tm_year + 1900) * 10000 + (tmv.tm_mon + 1) * 100 + tmv.tm_mday;
    } else {
        drawText((240 - tft.textWidth("--:--:--")) / 2, 46, "--:--:--", C_LABEL);
    }
    tft.endWrite();
}

// ---------- 公共骨架回调 ----------
static void onConnected() {
    drawMainPage();
}

static void onDisconnected() {
    Serial.println("WiFi disconnected, retrying...");
}

static void onSleep() {
    Serial.println("Sleep mode: display off");
}

static void onWake() {
    lastDayKey = -1; // 强制重画日期
    if (bootDone) drawMainPage();
    Serial.println("Wake up: display on");
}

// 每秒刷新时间；日期跨天时刷新日期
void updateClock() {
    time_t now = time(nullptr);
    if (now <= 0) return;
    struct tm tmv;
    localtime_r(&now, &tmv);

    static int lastSec = -1;
    int sec = tmv.tm_hour * 3600 + tmv.tm_min * 60 + tmv.tm_sec;
    if (sec != lastSec) {
        lastSec = sec;
        drawTime(tmv);
    }

    int dayKey = (tmv.tm_year + 1900) * 10000 + (tmv.tm_mon + 1) * 100 + tmv.tm_mday;
    if (dayKey != lastDayKey) {
        lastDayKey = dayKey;
        drawDate(tmv);
    }
}

void clockTick() {
    if (mainPageShown && !sleepSched.sleeping()) updateClock();
}

} // namespace

void configureClock(sd2::App &) {
    app.setHooks(drawBootPage, clockTick,
                 onConnected, onDisconnected, onSleep, onWake);
}
