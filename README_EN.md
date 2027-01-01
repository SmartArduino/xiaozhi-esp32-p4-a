[中文](README.md) | English

# XiaoZhi AI on the ESPP4-A dev board

Run the [XiaoZhi AI chatbot](https://github.com/78/xiaozhi-esp32) on the [ESPP4-A](https://github.com/SmartArduino/ESPP4-A) dev board: ESP32-P4, a 5-inch touch screen, a camera and dual-band Wi-Fi.

- **Dual-band Wi-Fi**: joins 2.4 GHz and 5 GHz networks. Voice over 5 GHz stutters less on a crowded 2.4 GHz band.
- **5-inch MIPI screen**: 480 × 854, large text and emoji.
- **Camera**: GC4023, wired into XiaoZhi's photo recognition flow.
- **One firmware**: the radio is inside the module, so there is no second chip to flash with ESP-Hosted.

This repository is not a copy of XiaoZhi. It holds only what the board needs: one board directory, one 75-line patch and a setup script.

**Board site:** [wiring and ESP-IDF setup](https://p4a.doit.am/en/docs/) · [pins and schematic](https://p4a.doit.am/en/hardware/) · [project page](https://p4a.doit.am/en/apps/xiaozhi/)

## Status

The firmware builds with ESP-IDF v6.1. It was flashed to the board for debugging during development, but no test record was kept, so none of the functions (conversation, touch, camera recognition, long-run stability) is confirmed yet. Treat it as not fully tested. Please open an [issue](https://github.com/SmartArduino/xiaozhi-esp32-p4-a/issues) if something fails.

## Quick start

You need ESP-IDF v6.1, the version this port was built with.

```bash
git clone https://github.com/SmartArduino/xiaozhi-esp32-p4-a
cd xiaozhi-esp32-p4-a
sh setup.sh
cd xiaozhi-esp32
python scripts/build.py doit/esp32-p4-devkit
```

`setup.sh` fetches XiaoZhi and checks out commit `a78ca19`, which this port is based on, fetches the ESPP4-A repository (wireless and camera drivers), then applies the patch and adds the board directory. On Windows, run it in Git Bash.

The first build downloads dependencies and takes about 15 minutes. The result is `build/merged-binary.bin`.

## Flash

Use the board's UART port. The module must have 16 MB of flash.

```bash
python -m esptool --chip esp32p4 -p /dev/ttyUSB0 -b 921600 write-flash 0x0 build/merged-binary.bin
```

ESP32-P4 chips of revision v3.x need esptool 4.12.0 or later (`pip install -U esptool`).

## Wi-Fi setup

When the screen asks for Wi-Fi setup, join the hotspot the device opens with your phone, pick your network on the page that appears and enter the password.

One difference from other boards: the device does not test the password. It saves and restarts. With a wrong password the connection times out and the device returns to setup by itself. See "What was changed" for the reason.

## Hardware

| Function | Part |
| --- | --- |
| Processor | ESP32-P4 (built for chip revision v3.x) |
| Wireless | Inside the ESPP4-A module: 2.4 / 5 GHz Wi-Fi and BLE |
| Screen | 5" MIPI-DSI, ST7102, 480 × 854, touch |
| Camera | GC4023, MIPI-CSI |
| Audio | ES8311, on-board microphone, NS4150 amplifier |
| Button | BOOT: click to start or stop talking; click during start-up for Wi-Fi setup |

Where to buy: [Doiting store](https://www.doiting.com/product/esp32-p4-development-board-with-espp4-a-module-dual-core-risc-v-dual-band-wi-fi-6-bluetooth-5-4-mipi/) (international) · [Taobao](https://item.taobao.com/item.htm?id=1095988190697) (China).

## What was changed

| Where | What |
| --- | --- |
| [`board/doit/esp32-p4-devkit/`](board/doit/esp32-p4-devkit/) | The new board: screen, touch, audio, camera, button |
| `board/.../esp-wifi-connect/` | XiaoZhi's Wi-Fi setup component 3.3.1 with a hotspot-only mode added |
| [`patches/xiaozhi-esp32-a78ca19.patch`](patches/xiaozhi-esp32-a78ca19.patch) | Changes to XiaoZhi's shared files: registers the board and its fonts, and makes this board use `p4_wireless` instead of esp-hosted. Other boards are unaffected |

Why the setup component was changed: the module's wireless driver, `p4_wireless`, cannot run a hotspot and a client connection together (APSTA), which XiaoZhi's setup flow relies on. The modified version scans for networks once, then opens the setup page in hotspot-only mode.

## Known limits

- The backlight is on or off; brightness cannot be set.
- XiaoZhi's Bluetooth (BluFi) setup is not supported: it uses Bluedroid, and `p4_wireless` supports NimBLE only.
- The firmware is built for size (`-Os`); otherwise it does not fit the OTA partition.
- Based on XiaoZhi as of 1 November 2026. Later upstream changes are not included.
- ESP32-P4 chips of revision v1.x need a different PSRAM setting and a rebuild.

## The same board runs PXA

XiaoZhi turns the board into a voice assistant. The same ESPP4-A board also runs [PXA](https://pxa.doit.am), an open-source app system with a desktop and an app store, where apps and games install over Wi-Fi. They are separate firmwares, and you switch by flashing. Flash PXA from the browser: [pxa.doit.am/flash](https://pxa.doit.am/flash).

## Related projects

- [ESPP4-A](https://github.com/SmartArduino/ESPP4-A): module and board documentation, drivers and examples.
- [esp32-p4-home-hub](https://github.com/SmartArduino/esp32-p4-home-hub): a smart-home hub without a Raspberry Pi.
- [esp32-p4-ha-panel](https://github.com/SmartArduino/esp32-p4-ha-panel): Home Assistant touch panel with a camera.
- [esp32-p4-airscope](https://github.com/SmartArduino/esp32-p4-airscope): dual-band Wi-Fi and BLE scanner.
- [esp32-p4-wifi-csi](https://github.com/SmartArduino/esp32-p4-wifi-csi): camera-free activity recognition from 5 GHz Wi-Fi CSI, with inference on an ESP32-P4 (built for the Espressif Function EV Board).
- [esp32-p4-live-voice](https://github.com/SmartArduino/esp32-p4-live-voice): live voice and video conversation with the OpenAI Live API, with Wi-Fi and API key set over Bluetooth from a web page (unofficial, not run on the board yet).
- [esp32-p4-cast](https://github.com/SmartArduino/esp32-p4-cast): a wireless display for Android phone mirroring, a PC screen shared from the browser, photos, and AirPlay and DLNA music (it builds, not run on the board yet).
- [esp32-p4-matter-panel](https://github.com/SmartArduino/esp32-p4-matter-panel): a Matter controller with a touch screen: scan a device's QR code with the camera, then control lights, blinds, climate, locks and sensors over the local network (it builds, not run on the board yet).
- [tessera-deck](https://github.com/SmartArduino/tessera-deck/tree/espp4-a): a touch macro panel for your PC on the same board, connected over USB (port of an MIT project; it builds, not run on the board yet).
- [awesome-esp32-p4](https://github.com/SmartArduino/awesome-esp32-p4): 130+ open-source projects for the ESP32-P4.

## License

The board code and the patch in this repository are released under the MIT licence, the same as XiaoZhi. See [LICENSE](LICENSE).

- `board/doit/esp32-p4-devkit/esp-wifi-connect/` comes from [78/esp-wifi-connect](https://github.com/78/esp-wifi-connect) (MIT); its licence file is kept in that directory.
- XiaoZhi itself is fetched from upstream by `setup.sh`; its licence is in [LICENSE.xiaozhi-esp32](LICENSE.xiaozhi-esp32).
- `p4_wireless` in ESPP4-A is a prebuilt library under its own licence.

This is a community port, not an official XiaoZhi release.
