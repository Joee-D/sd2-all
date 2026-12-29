// ============================================================
//  DeepSeek 余额界面
//  接口: GET https://api.deepseek.com/user/balance
// ============================================================

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <time.h>
#include <TFT_eSPI.h>
#include <SD2Common.h>
#include <Sd2App.h>

#include "DeepSeekClient.h"
#include "DeepSeekLogo.h"
#include "Features.h"
#include "config.h"

extern sd2::App app;

namespace {

TFT_eSPI &tft = app.tft;
sd2::Wifi &wifi = app.wifi;
sd2::SleepScheduler &sleepSched = app.sleep;
bool &bootDone = app.bootDone;
uint32_t &lastFetchMs = app.lastFetchMs;

bool hasData = false;
DeepSeekBalance lastData;
time_t lastUpdateTime = 0;

void drawText(int x, int y, const String &s, uint16_t color,
              const GFXfont *font) {
    tft.setFreeFont(font);
    tft.setTextColor(color);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(s, x, y);
}

int textWidth(const String &s, const GFXfont *font) {
    tft.setFreeFont(font);
    return tft.textWidth(s);
}

void drawBootPage(bool fail) {
    tft.fillScreen(C_BG);
    tft.pushImage((240 - DS_LOGO_W) / 2, 100,
                  DS_LOGO_W, DS_LOGO_H, ds_logo);
    const char *hint = fail ? "WiFi failed, retrying..."
                            : "Connecting WiFi...";
    int tw = textWidth(hint, &FreeSans9pt7b);
    drawText((240 - tw) / 2, 148, hint,
             fail ? C_RED : C_LABEL, &FreeSans9pt7b);
}

void drawBigTotal() {
    tft.fillRect(10, 44, 220, 64, C_BG);
    String total = hasData
        ? sd2::trimNumber(lastData.total_balance) : "--";
    tft.setTextFont(7);
    tft.setTextDatum(TL_DATUM);
    int w = tft.textWidth(total, 7);
    int x = (240 - w) / 2;
    tft.setTextColor(C_SHADOW);
    tft.drawString(total, x + 1, 55);
    tft.setTextColor(C_WHITE);
    tft.drawString(total, x, 54);
}

void drawRowValue(int y, const String &value) {
    tft.fillRect(124, y - 4, 102, 24, C_CARD);
    drawText(128, y, value, C_WHITE, &FreeSans9pt7b);
}

void drawDate() {
    tft.fillRect(0, 206, 240, 34, C_BG);
    String s = "----";
    if (lastUpdateTime > 0) {
        s = sd2::formatLocalTime(lastUpdateTime, "%Y-%m-%d %H:%M");
    }
    drawText((240 - textWidth(s, &FreeSans9pt7b)) / 2,
             214, s, C_DATE, &FreeSans9pt7b);
}

void drawMainPage() {
    tft.startWrite();
    tft.fillScreen(C_BG);

    tft.pushImage(10, 1, DS_LOGO_W, DS_LOGO_H, ds_logo);
    tft.drawFastHLine(16, 40, 208, C_BORDER);
    drawBigTotal();

    tft.fillRoundRect(12, 112, 216, 88, 12, C_CARD);
    tft.drawRoundRect(12, 112, 216, 88, 12, C_BORDER);
    tft.fillCircle(20, 134, 3, C_ACCENT);
    tft.fillCircle(20, 172, 3, C_GREEN);
    drawText(26, 128, "TOP-UP", C_LABEL, &FreeSans9pt7b);
    drawText(26, 166, "GRANTED", C_LABEL, &FreeSans9pt7b);
    tft.drawFastHLine(36, 154, 168, C_BORDER);

    drawRowValue(128, hasData
        ? sd2::trimNumber(lastData.topped_up_balance) : "--");
    drawRowValue(166, hasData
        ? sd2::trimNumber(lastData.granted_balance) : "--");
    drawDate();
    tft.endWrite();
}

void onConnected() {
    drawMainPage();
}

void onWake() {
    if (bootDone) drawMainPage();
}

void handleFetch() {
    if (!wifi.connected() || sleepSched.sleeping()) return;
    if (millis() - lastFetchMs < DEEPSEEK_POLL_INTERVAL_MS) return;

    if (strlen(DEEPSEEK_API_KEY) < 20 ||
        strncmp(DEEPSEEK_API_KEY, "sk-", 3) != 0) {
        lastFetchMs = millis();
        return;
    }

    DeepSeekBalance d;
    bool ok = fetchDeepSeekBalance(d);
    lastFetchMs = millis();

    if (ok) {
        hasData = true;
        lastData = d;
        lastUpdateTime = time(nullptr);
        Serial.printf("Balance: %s %s (available=%d)\n",
                      d.total_balance.c_str(), d.currency.c_str(),
                      d.is_available);
        tft.startWrite();
        drawBigTotal();
        drawRowValue(128, sd2::trimNumber(d.topped_up_balance));
        drawRowValue(166, sd2::trimNumber(d.granted_balance));
        drawDate();
        tft.endWrite();
    } else {
        Serial.printf("Fetch failed: %s (HTTP %d)\n",
                      d.error.c_str(), d.http_code);
        if (!hasData) {
            tft.startWrite();
            drawBigTotal();
            tft.endWrite();
        }
    }
}

} // namespace

void configureDeepSeek(sd2::App &) {
    app.setHooks(drawBootPage, handleFetch,
                 onConnected, nullptr, nullptr, onWake);
}
