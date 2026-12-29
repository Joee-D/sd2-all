#pragma once

#include <Arduino.h>
#include <Sd2App.h>

// 各功能只通过公共运行骨架挂载回调，不共享业务全局变量。
void configureDeepSeek(sd2::App &app);
void configureClock(sd2::App &app);
void configureOpenWrtTraffic(sd2::App &app);
