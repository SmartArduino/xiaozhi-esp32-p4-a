# DOIT ESP32-P4 DevKit（四博智联）

基于 [ESPP4-A](https://github.com/SmartArduino/ESPP4-A) 模组的开发板：ESP32-P4，模组内置双频 Wi-Fi（2.4 / 5 GHz）和 BLE。

## 硬件

| 功能 | 器件 | 说明 |
| --- | --- | --- |
| 屏幕 | 5 寸 MIPI DSI，ST7102，480 × 854 | 选配；触摸为同一颗 TDDI 芯片，按 ST7123 协议读取 |
| 摄像头 | GC4023，MIPI CSI 2-lane | 选配；驱动来自 ESPP4-A 仓库的 `gc4023` 组件 |
| 音频 | ES8311 + 板载模拟麦克风 + NS4150 功放 | |
| 无线 | 模组内置，SDIO 接入 | 驱动为 ESPP4-A 仓库的 `p4_wireless` 组件，不使用 esp-hosted |

## 编译

`p4_wireless` 和 `gc4023` 以本地路径依赖引入，ESPP4-A 仓库需要和 xiaozhi-esp32 放在同一级目录。
[xiaozhi-esp32-p4-a](https://github.com/SmartArduino/xiaozhi-esp32-p4-a) 仓库的 `setup.sh` 会按这个结构准备好：

```
xiaozhi-esp32-p4-a/
├── ESPP4-A/
└── xiaozhi-esp32/
```

然后在 `xiaozhi-esp32` 目录下编译：

```bash
python scripts/build.py doit/esp32-p4-devkit
```

## 热点配网

`p4_wireless` 不支持 `WIFI_MODE_APSTA`，而 esp-wifi-connect 3.3.1 用它启动配网热点。本板使用目录下
`esp-wifi-connect/` 的修改版（其余板子仍用官方组件），在 `WIFI_MODE_APSTA` 返回 `ESP_ERR_NOT_SUPPORTED` 时：

1. 先以 STA 模式扫描一次周边网络，作为配网页面的网络列表；
2. 再以纯 AP 模式启动热点，不再定时刷新列表；
3. 提交后不做试连接，直接保存。密码错误时联网会超时，设备自动重新进入配网。

该改动对支持 APSTA 的芯片没有影响，适合提交到 [78/esp-wifi-connect](https://github.com/78/esp-wifi-connect) 上游。

## 已知限制

- `p4_wireless` 预编译库约 745 KB，16 MB 分区表下需用 `CONFIG_COMPILER_OPTIMIZATION_SIZE` 才能放进 OTA 分区。
- 蓝牙只支持 NimBLE，小智的 ESP-BluFi 配网依赖 Bluedroid，暂未适配。
