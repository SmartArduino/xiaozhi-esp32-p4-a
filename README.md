中文 | [English](README_EN.md)

# 小智 AI · ESPP4-A 开发板

把 [小智 AI 聊天机器人](https://github.com/78/xiaozhi-esp32) 跑在 [ESPP4-A](https://github.com/SmartArduino/ESPP4-A) 开发板上:ESP32-P4 + 5 寸触摸屏 + 摄像头 + 双频 Wi-Fi。

- **双频 Wi-Fi**:2.4 GHz 和 5 GHz 都能连,语音对话走 5 GHz 更不容易卡顿。
- **5 寸 MIPI 屏**:480 × 854,大字体、大表情。
- **摄像头**:GC4023,已接入小智的拍照识别流程。
- **只有一份固件**:模组内置无线,不需要给第二颗芯片单独烧录 ESP-Hosted。

本仓库不是小智的完整拷贝,只包含让它支持这块板子所需的东西:一个板级目录、一个 75 行的补丁和一个准备脚本。

**开发板资料站:** [接线和开发环境教程](https://p4a.doit.am/docs/) · [引脚和原理图](https://p4a.doit.am/hardware/) · [项目介绍](https://p4a.doit.am/apps/xiaozhi/)

## 状态

固件在 ESP-IDF v6.1 下编译通过。开发过程中曾烧录到开发板上调试,但没有留下测试记录,所以各项功能(对话、触摸、摄像头识别、长时间稳定性)是否正常目前都没有确认,请按"未经完整测试"对待。遇到问题欢迎提 [issue](https://github.com/SmartArduino/xiaozhi-esp32-p4-a/issues)。

## 快速开始

需要 ESP-IDF v6.1(本移植验证过的版本)。

```bash
git clone https://github.com/SmartArduino/xiaozhi-esp32-p4-a
cd xiaozhi-esp32-p4-a
sh setup.sh
cd xiaozhi-esp32
python scripts/build.py doit/esp32-p4-devkit
```

`setup.sh` 做三件事:拉取小智源码并切到本移植所基于的提交 `a78ca19`,拉取 ESPP4-A 仓库(提供无线和摄像头驱动),然后打补丁并放入板级目录。Windows 下在 Git Bash 里运行。

首次编译会下载依赖,约 15 分钟。输出 `build/merged-binary.bin`。

## 烧录

接开发板的 UART 口,模组需为 16 MB Flash:

```bash
python -m esptool --chip esp32p4 -p COM5 -b 921600 write-flash 0x0 build/merged-binary.bin
```

芯片版本为 v3.x 的 ESP32-P4 需要 esptool 4.12.0 及以上(`pip install -U esptool`)。

## 配网

上电后屏幕提示进入配网时,用手机连接设备发出的热点,在弹出的页面里选择 Wi-Fi 并输入密码。

和其他板子有一点不同:提交后设备不做试连接,直接保存并重启。密码填错时联网会超时,设备会自动重新进入配网。原因见下面的"改了什么"。

## 硬件

| 功能 | 器件 |
| --- | --- |
| 主控 | ESP32-P4(按芯片版本 v3.x 编译) |
| 无线 | ESPP4-A 模组内置,2.4 / 5 GHz Wi-Fi + BLE |
| 屏幕 | 5 寸 MIPI-DSI,ST7102,480 × 854,触摸 |
| 摄像头 | GC4023,MIPI-CSI |
| 音频 | ES8311 + 板载麦克风 + NS4150 功放 |
| 按键 | BOOT:单击开始 / 停止对话,启动阶段单击进入配网 |

购买:[淘宝](https://item.taobao.com/item.htm?id=1095988190697)(国内)· [Doiting 商城](https://www.doiting.com/product/esp32-p4-development-board-with-espp4-a-module-dual-core-risc-v-dual-band-wi-fi-6-bluetooth-5-4-mipi/)(海外)。

## 改了什么

| 位置 | 内容 |
| --- | --- |
| [`board/doit/esp32-p4-devkit/`](board/doit/esp32-p4-devkit/) | 新增的板级目录:屏幕、触摸、音频、摄像头、按键 |
| `board/.../esp-wifi-connect/` | 小智配网组件 3.3.1 的修改版,增加"纯热点"配网 |
| [`patches/xiaozhi-esp32-a78ca19.patch`](patches/xiaozhi-esp32-a78ca19.patch) | 小智公共文件的改动:注册板子、字体,以及让这块板子改用 `p4_wireless` 而不是 esp-hosted。其他板子不受影响 |

为什么要改配网组件:模组的无线驱动 `p4_wireless` 不支持热点和联网同时开启(APSTA),而小智原来的配网流程依赖它。修改版在不支持时先扫描一次周边网络,再以纯热点模式启动配网页面。

## 已知限制

- 背光只有开和关,不能调亮度。
- 不支持小智的蓝牙(BluFi)配网:它基于 Bluedroid,而 `p4_wireless` 只支持 NimBLE。
- 固件按尺寸优化编译(`-Os`),否则放不进 OTA 分区。
- 基于小智 2026 年 11 月 1 日的提交,没有跟进之后的上游更新。
- 芯片版本 v1.x 的 ESP32-P4 需要自行调整 PSRAM 配置后重新编译。

## 同一块板子还能跑 PXA

小智让这块板子变成语音助手。同一块 ESPP4-A 开发板还能运行 [PXA](https://pxa.doit.am),一个带桌面和应用商城的开源应用系统,应用和游戏通过 Wi-Fi 安装。两者是不同的固件,通过烧录切换。网页烧录 PXA:[pxa.doit.am/flash](https://pxa.doit.am/flash)。

## 相关项目

- [ESPP4-A](https://github.com/SmartArduino/ESPP4-A):模组与开发板资料、驱动和例程。
- [esp32-p4-home-hub](https://github.com/SmartArduino/esp32-p4-home-hub):不需要树莓派的智能家居中枢。
- [esp32-p4-ha-panel](https://github.com/SmartArduino/esp32-p4-ha-panel):Home Assistant 触摸中控屏 + 摄像头。
- [esp32-p4-airscope](https://github.com/SmartArduino/esp32-p4-airscope):双频 Wi-Fi 和 BLE 扫描仪。
- [esp32-p4-wifi-csi](https://github.com/SmartArduino/esp32-p4-wifi-csi):用 5 GHz Wi-Fi CSI 做无摄像头的人体活动识别,ESP32-P4 本地推理(基于乐鑫 Function EV Board)。
- [esp32-p4-live-voice](https://github.com/SmartArduino/esp32-p4-live-voice):用 OpenAI Live API 实时语音和画面对话,Wi-Fi 和 API Key 在网页上用蓝牙配置(非官方,还没有上板测试)。
- [esp32-p4-cast](https://github.com/SmartArduino/esp32-p4-cast):无线投屏接收器,支持安卓手机镜像、浏览器共享电脑屏幕、照片,以及隔空播放和 DLNA 音乐(已编译通过,还没有上板测试)。
- [esp32-p4-matter-panel](https://github.com/SmartArduino/esp32-p4-matter-panel):Matter 中控屏,用板上的摄像头扫码添加设备,在局域网内控制灯、窗帘、空调、门锁和传感器(已编译通过,还没有上板测试)。
- [tessera-deck](https://github.com/SmartArduino/tessera-deck/tree/espp4-a):电脑的触摸快捷键面板,用 USB 连接(移植自 MIT 开源项目,已编译通过,还没有上板测试)。
- [awesome-esp32-p4](https://github.com/SmartArduino/awesome-esp32-p4):130 多个 ESP32-P4 开源项目。

## 许可

本仓库的板级代码和补丁以 MIT 许可发布,与小智保持一致,见 [LICENSE](LICENSE)。

- `board/doit/esp32-p4-devkit/esp-wifi-connect/` 来自 [78/esp-wifi-connect](https://github.com/78/esp-wifi-connect)(MIT),许可文件保留在该目录内。
- 小智本体由 `setup.sh` 从上游获取,其许可见 [LICENSE.xiaozhi-esp32](LICENSE.xiaozhi-esp32)。
- ESPP4-A 中的 `p4_wireless` 是预编译库,使用它自己的许可。

本项目是社区移植,不是小智官方发布。
