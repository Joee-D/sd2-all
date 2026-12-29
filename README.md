# SD2 小电视 · 多功能固件

在 [SD2 小电视](https://oshwhub.com/Q21182889/esp-xiao-dian-shi)（ESP8266 + 1.3 寸 ST7789 240×240 屏幕）上按配置运行 **DeepSeek 余额、时钟和 OpenWrt 网速监控**。

本项目已经合并了原 `sd2-deepseek-balance`、`sd2-clock` 和 `sd2-openwrt-traffic` 三个功能。设备默认显示 DeepSeek 余额；在 `config/config.h` 中选择功能并重新编译上传即可切换。

## 屏幕效果

以下保持使用 DeepSeek 模式的原始截图：

![DeepSeek 余额模式屏幕效果](images/screenshot.jpg)

## 支持的功能

| 配置值 | 屏幕内容 | 数据来源 |
|--------|----------|----------|
| `SD2_FEATURE_DEEPSEEK` | 总余额、充值余额、赠送余额、更新时间 | DeepSeek 官方余额接口 |
| `SD2_FEATURE_CLOCK` | 七段大号 `HH:MM:SS`、日期和英文星期 | NTP |
| `SD2_FEATURE_TRAFFIC` | 上/下行速率、最近 60 秒曲线、CPU、内存、温度 | OpenWrt 上的 `router/traffic` CGI |

三个功能共用 WiFi 重连、NTP 校时、定时休眠、背光和 TFT_eSPI 绘制。默认休眠时段为 00:00–07:00，可在配置中关闭或修改。

## 单固件说明

ESP8266 的内存足够容纳全部功能，因此这里不再维护三套固件源码，也没有采用“按功能分别打包”的方案。三份界面和业务逻辑全部编入同一个固件工程，由 `SD2_ACTIVE_FEATURE` 选择实际运行的功能。

当前完整版本的编译结果为：

| 资源 | 使用量 | 占用比例 |
|------|--------|----------|
| Flash | 469,435 / 1,044,464 字节 | 44.9% |
| 静态 RAM | 32,988 / 81,920 字节 | 40.3% |

具体数值会随依赖版本和配置略有变化。运行时只挂载所选功能的回调；DeepSeek 的 HTTPS 证书对象只在真正发起请求时初始化，未启用时不会长期占用 TLS 连接对象。流量模式的 60 点曲线使用约 480 字节静态数组。

## 硬件

| 项目 | 说明 |
|------|------|
| 主控 | ESP8266（ESP-12E/F），PlatformIO `board = nodemcuv2` |
| 屏幕 | ST7789，240×240，SPI，**无 CS**，MISO 未接 |
| 烧录 | Micro USB + 板载 CH340 |

引脚已固化在板级配置 `config/tft_setup.h`：

| 功能 | NodeMCU | GPIO |
|------|---------|------|
| TFT DC | D3 | GPIO0 |
| TFT RST | D4 | GPIO2 |
| TFT SCLK | D5 | GPIO14 |
| TFT MOSI | D7 | GPIO13 |
| 背光 | D1 | GPIO5 |

## 快速开始

1. 克隆本项目：

   ```bash
   git clone <仓库地址>
   ```

   公共运行骨架在 `src/common`，板级配置在 `config`，源码已经全部包含在项目内。

2. 用 VS Code 打开本工程，并安装 PlatformIO 插件。
3. 复制配置模板：

   ```bash
   cp config/config.example.h config/config.h
   ```

4. 编辑 `config/config.h`：
   - 保留三个 `SD2_FEATURE_*` 常量，并把 `SD2_ACTIVE_FEATURE` 改成要运行的功能。
   - 填写 `WIFI_SSID`、`WIFI_PASSWORD`。
   - DeepSeek 模式填写 `DEEPSEEK_API_KEY`；流量模式按实际路由器填写 `ROUTER_HOST`、`ROUTER_PORT`。
   - 按需修改各模式的刷新间隔、NTP、休眠时段和 `BRIGHTNESS`（0–1023）。

   例如切换到时钟：

   ```cpp
   const uint8_t SD2_ACTIVE_FEATURE = SD2_FEATURE_CLOCK;
   ```

5. 连接设备并编译上传：

   ```bash
   pio run -t upload
   ```

6. 串口监视器波特率为 921600，可查看 WiFi、NTP、堆内存和当前运行模式日志。

配置会在编译时写入固件；修改功能选择后需要重新执行一次 `pio run -t upload`。

## OpenWrt 流量模式

路由器端不需要常驻服务，只需部署一个读取接口计数器的小型 CGI：

```bash
scp router/traffic root@192.168.1.1:/www/cgi-bin/traffic
ssh root@192.168.1.1 "chmod +x /www/cgi-bin/traffic"
```

脚本默认监控 `pppoe-wan`。要监控其他接口，修改脚本中的 `IFACE`，例如 `br-lan` 或 `eth0`。脚本返回当前下载/上传速率、CPU、内存和温度；速率方向约定为 `rx` 下载、`tx` 上传。

## 配置说明

- `DEEPSEEK_POLL_INTERVAL_MS` 默认 5 分钟。
- `OPENWRT_POLL_INTERVAL_MS` 默认 1 秒，`CHART_POINTS` 为 60，即显示最近 1 分钟曲线。
- `VERIFY_TLS_CERT` 默认开启，内置 DeepSeek 的 DigiCert Global Root G2 根证书。
- `SLEEP_START_HOUR` 与 `SLEEP_END_HOUR` 都设为 `-1` 可关闭自动休眠。

## 目录结构

```text
config/
├── config.h                  本地用户配置（不入库）
├── config.example.h          用户配置模板
├── sd2-st7789.ini            板级 PlatformIO 配置
└── tft_setup.h               ST7789 驱动与引脚固定配置
src/
├── main.cpp                  固件入口与功能分发
├── common/                   WiFi、NTP、休眠、HTTP/HTTPS 等公共能力
└── features/
    ├── Features.h            三个功能的统一入口
    ├── Clock.cpp             时钟界面和刷新逻辑
    ├── DeepSeek.cpp          DeepSeek 余额界面
    ├── DeepSeekClient.h      DeepSeek HTTPS 请求与 JSON 解析
    ├── DeepSeekCert.h        DeepSeek HTTPS 根证书
    ├── DeepSeekLogo.h        DeepSeek 字标
    ├── OpenWrtTraffic.cpp    OpenWrt 流量界面
    └── OpenWrtClient.h       路由器明文 HTTP 请求
router/
└── traffic                   OpenWrt CGI 数据接口
images/
└── screenshot.jpg            DeepSeek 模式屏幕截图
```

## 工作原理

1. 开机按配置绘制对应启动页并连接 WiFi。
2. 通过 NTP 同步本地时间。时钟在同步后显示时间；DeepSeek 在同步后才会执行证书校验。
3. 根据所选功能执行对应任务：
   - DeepSeek 请求 `GET /user/balance`，解析总余额、充值余额和赠送余额。
   - OpenWrt 每秒获取 `GET /cgi-bin/traffic`，本地维护最近 60 点曲线并增量刷新变化区域。
   - 时钟每秒刷新变化的时间数字，跨天时重画日期卡片。
4. 进入休眠时段后关闭背光并暂停刷新，到点自动恢复显示和请求。

## 常见问题

**显示 “Network error”**

先确认 WiFi 可以访问对应服务。串口日志中的 `TLS connect failed` 会给出 BearSSL 错误。若确定是当前网络证书链异常，可临时把 `VERIFY_TLS_CERT` 设为 `0`，不推荐长期关闭。

**余额模式显示 “Bad API key”**

检查 DeepSeek API Key 是否正确、有效，并确认当前功能选择为 DeepSeek。

**流量模式没有数据**

确认小电视能访问 `ROUTER_HOST`，路由器已部署可执行的 `/www/cgi-bin/traffic`，且脚本中的 `IFACE` 存在。浏览器访问 `http://路由器地址/cgi-bin/traffic` 应返回一行 JSON。

**屏幕花屏或烧录失败**

屏幕必须是 SD2 使用的 ST7789 240×240 无 CS 配置。烧录失败时确认数据线可传数据，并可将上传速度改为 `115200`。背光亮度范围是 0–1023。

## 参考

- 硬件开源：<https://oshwhub.com/Q21182889/esp-xiao-dian-shi>
- 固件参考：<https://github.com/Jason6111/sd2>
- DeepSeek 余额接口：<https://api-docs.deepseek.com/zh-cn/api/get-user-balance>
