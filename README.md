# ESP32-DIV-CN

ESP32-DIV V2 简体中文汉化项目，基于 [CiferTech / ESP32-DIV](https://github.com/cifertech/ESP32-DIV) 官方 **v1.7.2**，上游基线提交为 [`90f7967`](https://github.com/cifertech/ESP32-DIV/commit/90f7967)，汉化分支为 **`zh-cn-v1.7.2`**。

本项目以完整、易维护的简体中文用户界面为目标，提供中英文切换、独立中文点阵字库和 NVS 语言设置保存，并附带独立接入补丁与上游版本迁移工具。汉化主要位于显示层，保留原版硬件定义与功能设计；实际硬件兼容性仍需真机验收。

> **当前为测试阶段，尚未完成真机验证。** 编译和主机端测试已有工程记录，不能替代实际硬件验收。刷写前请备份原始固件，并保留官方固件用于恢复。

## 特性与进度

- 简体中文菜单、设置、按钮、操作提示及状态信息；部分动态文本仍可能显示英文。
- **设置 → 语言** 可切换简体中文与 English，文档记录默认中文，语言设置保存在 NVS，设计为重启后保留。
- 独立的 10px / 12px 中文点阵字库，生成统计为 **896 字**；可通过翻译源和额外字符表扩展。
- 翻译、字库、运行时代码分离，附带独立汉化补丁、资源生成脚本、迁移说明及主机端测试工具。

| 工作项 | 当前状态 |
| --- | --- |
| 中文界面、字库、双语切换与 NVS 保存 | 已有实现；真机效果待验收 |
| 固件编译、链接与主机端测试 | 编译与链接见已有报告；1,066 条词条主机复测通过 |
| 独立补丁、上游迁移工具与说明 | 已提供；新版上游需重新适配与测试 |
| 真机启动、显示及功能兼容性测试 | 未完成 |
| 预发布版本标记 | `v1.7.2-zh-CN-beta.4`（Pre-release；未完成真机验证） |
| 正式稳定版 | 尚未发布 |

**翻译统计口径：** 以下数字来自同一次生成（`zh_cn/reports/i18n_stats.json`）。人工翻译条目 1,044 个，另有 22 个由相邻字符串字面量自动拼接，有效词条共 **1,066** 个，其中精确匹配项 981 个、printf 格式模板 85 个；主机测试逐条验证的就是这 1,066 个。源码中扫描到 1,365 个疑似界面字符串，其中 **996 个已有译文覆盖**（一条译文可覆盖多处使用，所以不等于词条数）。

## 文件与文档入口

| 入口 | 内容 |
| --- | --- |
| [汉化详细说明](zh_cn/README.md) | 功能、目录、预览说明及限制 |
| [编译与烧录](zh_cn/docs/BUILD_FLASH.md) | 环境、构建、刷写、语言切换及恢复官方固件 |
| [固件与校验文件](zh_cn/release/) | V2 整包、应用镜像及 `SHA256SUMS.txt` |
| [翻译源文件](zh_cn/lang/parts/) | 按模块维护的英文与中文对照 |
| [独立接入补丁](zh_cn/patches/0001-zh-cn-integration.patch) | 对上游源码的汉化接入修改 |
| [上游版本迁移](zh_cn/docs/MIGRATION.md) | 接入脚本、补翻译及重新验收流程 |
| [编译与测试报告](zh_cn/reports/BUILD_TEST_REPORT.md) | 工具链、内存占用、兼容性比对与已知限制 |
| [主机端测试](zh_cn/test/host/) / [预览图](zh_cn/preview/) | 测试脚本、渲染器及 9 组中英界面预览 |

## 安装与使用

请先阅读[编译与烧录说明](zh_cn/docs/BUILD_FLASH.md)，确认设备为适配的 **ESP32-DIV V2**，备份原始固件，再使用对应文件。下载后应按 [`SHA256SUMS.txt`](zh_cn/release/SHA256SUMS.txt) 核对校验值，并严格区分整包镜像与应用镜像，按该文档的方式刷写或更新。

自行编译请从本分支源码开始，按文档准备依赖和工具链；修改翻译或扩展字库后应重新生成资源、编译并运行主机测试。首次刷写需检查启动、触摸、菜单显示及语言切换，重启后确认设置是否保存。出现异常时保留复现信息，并按文档恢复官方固件。

## 测试记录与已知限制

仓库接入验收已重新计算两个固件文件的 SHA256，与 `SHA256SUMS.txt` 一致；整包的引导程序、分区表及 `boot_app0` 区域与官方固件相同，整包中的应用内容也与单独应用镜像一致。这些检查仅验证文件完整性与布局，不能证明设备运行正常。

工程报告记录固件编译与链接通过；本次未重新执行 ESP32 固件编译。已使用 MSVC 19.51 独立编译原主机测试，**981 个精确项、85 个格式模板，共 1,066 条全部通过，失败数为 0**，保留 84 条宽度提示。重新生成的 9 组、18 张中英预览与仓库图片逐像素一致，**均不是真机截图**。完整固件的 QEMU 对照试验未进入菜单：官方与汉化镜像均在加载后断言并重启；根因已逐层定位为 QEMU 的 Flash 型号/LEDC/蓝牙模型缺失与上游全局构造中的 FPU 使用（真机影响 **UNKNOWN**），详见[根因分析](zh_cn/reports/QEMU_BOOT_ANALYSIS.md)和[仿真报告](zh_cn/reports/SIMULATION_2026-12-11.md)。

当前限制包括：

- **尚无真机验收结果**，启动、触摸、设置持久化及原版功能兼容性均需测试。
- 不匹配字典或格式模板的动态拼接文本可能保留英文；GPS 卫星面板的部分 Sprite 文本仍为英文缩写。
- 字库仅包含已收录字符，未收录的中文 SSID、文件名或生僻字会显示为 `?`。
- 部分译文比英文更宽；长中文可能出现截断、溢出或行首标点，需要结合真机继续检查排版。
- 键盘仍提供英文字母和符号，未新增中文输入法。
- 迁移工具用于辅助接入；上游改动可能使锚点失效，需处理提示、检查分区与依赖并重新测试。

当前预发布版本为 **`v1.7.2-zh-CN-beta.4`**（待创建标签），下载见 [Releases](https://github.com/hdpzm/ESP32-DIV-CN/releases)。`beta.2` 修复长 RFID 模板（匹配器捕获上限由 8 提到 24）；`beta.4` 把上限调到 40 并加入占位符数量检查，**并把上游 `currentBatteryVoltage` 的浮点/ADC 读取从 C++ 静态初始化移到 `setup()`**（IDF 不支持调度器启动前的协处理器异常，见 [QEMU 根因分析](zh_cn/reports/QEMU_BOOT_ANALYSIS.md)），固件已重新构建、SHA256 已更新；`beta.3` 只是文档中提到过的版本号，**标签从未创建**，请直接使用 `beta.4`。`beta.1`、`beta.2` 保留为历史版本，其中 `beta.1` 仍含旧的 8 捕获上限问题，`beta.2` 的上限为 24（无余量）。`beta.4` 标记为 **Pre-release**，尚未完成真机验证；正式稳定版需在硬件验收完成后再评估。

## 上游、致谢与授权

感谢 [CiferTech / ESP32-DIV](https://github.com/cifertech/ESP32-DIV) 提供原项目，以及 [TakWolf / Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) 提供点阵字体。保留上游源码、提交历史、作者信息及授权声明。

上游采用 [MIT 许可证](LICENSE)；中文字体采用 **SIL Open Font License 1.1**，完整声明见 [`zh_cn/font/OFL-FusionPixel.txt`](zh_cn/font/OFL-FusionPixel.txt)。使用或分发时请一并保留相应许可证及版权信息。

---

## 上游原始项目说明

<div align="center">

  <img src="https://github.com/user-attachments/assets/1f70e8ba-d8be-4889-959a-700294068a3e" alt="ESP32-DIV Banner" width="100%"/>

  <br/>
  <br/>

  <p align="center">
    <a href="https://github.com/cifertech/ESP32-DIV"><img src="https://img.shields.io/static/v1?label=cifertech&message=ESP32-DIV&color=orange&logo=github"/></a>
    <a href="https://github.com/cifertech/ESP32-DIV"><img src="https://img.shields.io/github/stars/cifertech/ESP32-DIV?style=social"/></a>
    <a href="https://github.com/cifertech/ESP32-DIV"><img src="https://img.shields.io/github/forks/cifertech/ESP32-DIV?style=social"/></a>
    <img src="https://img.shields.io/github/downloads/cifertech/esp32-div/total?color=orange&label=downloads&logo=github"/>
    <img src="https://img.shields.io/badge/ESP32-Offensive%20%2B%20Defensive-orange?logo=espressif"/>
    <img src="https://img.shields.io/badge/license-MIT-orange"/>
  </p>

  <p align="center">
    <a href="https://twitter.com/techcifer"><img src="https://img.shields.io/badge/Twitter-orange?logo=x&logoColor=black"/></a>
    <a href="https://www.instagram.com/cifertech/"><img src="https://img.shields.io/badge/Instagram-orange?logo=instagram&logoColor=black"/></a>
    <a href="https://www.youtube.com/c/techcifer"><img src="https://img.shields.io/badge/YouTube-orange?logo=youtube&logoColor=black"/></a>
    <a href="https://cifertech.net/"><img src="https://img.shields.io/badge/Website-orange?logo=googlechrome&logoColor=black"/></a>
  </p>

</div>

&nbsp;

## 📖 Explore the ESP32-DIV Wiki

Complete project story, in-depth tutorials, and all the features in [Wiki](https://github.com/cifertech/ESP32-DIV/wiki)! From Wi-Fi deauthentication attacks to Sub-GHz signal replay, the Wiki covers everything you need to get started. [Click here to explore now!](https://github.com/cifertech/ESP32-DIV/wiki)

> ⚡ **Skip the IDE** — flash directly from your browser at [cifertech.github.io/ESP32-DIV](https://cifertech.github.io/ESP32-DIV)

<div>&nbsp;</div>

<!-- About the Project -->
## :star2: About the Project
ESP32-DIV is an open-source, multi-band wireless toolkit built on the **ESP32-S3**. It covers Wi-Fi, BLE, 2.4GHz, Sub-GHz, IR, RFID/NFC, and GPS. all from a compact handheld device with a touchscreen UI. Whether you're analyzing wireless traffic, testing signal resilience, or building your own RF tools, ESP32-DIV gives you a single platform to do it all.


> [!WARNING]
> This project is intended for **educational and research purposes only**. Use only on networks and devices you own or have explicit permission to test. Unauthorized use may violate local laws.





<!-- Features -->
## :dart: Features
<details>
<summary><strong>📡 Wi-Fi</strong></summary>
  
| Tool | Description |
|------|-------------|
| Packet Monitor | Real-time waterfall graph across all 14 channels; optional PCAP logging to SD |
| Wi-Fi Scanner | Lists nearby networks with extended details |
| Beacon Spammer | Broadcasts fake SSIDs (custom or random) |
| Deauth Attack | Sends deauthentication frames to disrupt client connections |
| Deauth Detector | Monitors for incoming deauth attacks |
| Captive Portal | AP + DNS + web server; clone networks and force sign-in pages |
| Probe Flood | Floods probe requests to stress-test APs |
| Hidden SSID Revealer | Forces hidden networks to expose their SSID |
| WPS Scanner | Detects access points with WPS enabled |
| ARP Scanner | Maps all devices on a network with IP and MAC after joining |
| Karma Attack | Listens for probe requests and impersonates saved networks to auto-connect devices |

</details>
<details>
<summary><strong>🔵 Bluetooth</strong></summary>
  
| Tool | Description |
|------|-------------|
| BLE Scanner | Discovers hidden and visible BLE devices |
| BLE Sniffer | Tracks MAC, RSSI, packet count, and last-seen time |
| BLE Spoofer | Broadcasts fake BLE advertisements |
| Sour Apple | Spoof Apple BLE advertisements (e.g., AirDrop popups) |
| BLE Jammer | Disrupts BLE and classic Bluetooth channels |
| BLE Rubber Ducky | Acts as a BLE keyboard; executes scripts from `/ducky` on SD |
| AirTag Spoofer | Broadcasts fake AirTag signals into the Find My network |
| AirTag Sniffer | Monitors for AirTags in range |
| Skimmer Detect | Scans for BLE signatures matching known card skimmer profiles |

</details>
<details>
<summary><strong>📶 2.4GHz / NRF24</strong></summary>
  
| Tool | Description |
|------|-------------|
| 2.4GHz Scanner | Spectrum analyzer across 128 channels (Zigbee, custom RF, etc.) |
| Protokill | Disrupts Zigbee, Wi-Fi, and other 2.4GHz protocols |
| ESB Sniffer | Passively captures Enhanced ShockBurst NRF24 packets |
| ESB Replay | Replays captured ESB packets |
| MouseJack Scan | Detects vulnerable wireless mice and keyboards |
| MouseJack Inject | Injects keystrokes into vulnerable wireless receivers |

</details>
<details>
<summary><strong>📻 Sub-GHz</strong></summary>
  
| Tool | Description |
|------|-------------|
| Replay Attack | Captures and replays Sub-GHz commands (e.g., garage doors, remotes) |
| Sub-GHz Jammer | Disrupts Sub-GHz communication across various bands |
| Saved Profiles | Stores and manages captured signal profiles |
| De Bruijn / Brute Force | Cycles through all possible fixed codes for Sub-GHz remotes |
| Jamming Detector | Receive-only monitor that detects Sub-GHz jamming attacks (e.g. car-fob jamming) |

</details>
<details>
<summary><strong>📺 Infrared (IR)</strong></summary>
  
| Tool | Description |
|------|-------------|
| IR Replay Attack | Captures real IR presses, visualizes, replays, and saves to SD |
| IR Saved Profiles | Browses IR captures; preserves signal and carrier frequency |
| Universal IR Controller | Built-in profiles, SD imports, favorites, and remote-style control |

</details>
<details>
<summary><strong>🧲 RFID / NFC</strong></summary>
  
| Tool | Description |
|------|-------------|
| Card Reader | Reads UID and tag identification |
| Card Clone | Copies supported writable tags |
| Dump | Reads sectors/blocks when keys are available |
| Decode Access | Interprets access bits and ACL-style fields from dumps |
| Erase | Wipes supported writable tags |
| Jam Reader | Impedes another reader with RF patterns |
| Tag Disrupt | Advanced disruption flows for authorized physical tests |
| Disrupt Emulate | Disruption combined with emulation-style flows |

</details>
<details>
<summary><strong>🛰️ GPS</strong></summary>
  
| Tool | Description |
|------|-------------|
| Wardriver | Logs GNSS position with Wi-Fi/BLE observations to SD |
| Satellite Scanner | Shows satellites in view, signal strength, and fix diagnostics |

</details>
<details>
<summary><strong>🧰 Device & System</strong></summary>
  
| Tool | Description |
|------|-------------|
| Serial Monitor | Mirrors serial traffic on the TFT for field debugging |
| SD File Manager | Browses and manages files on the SD card |
| Update Firmware | Flashes new firmware from SD |
| Touch Calibrate | Four-corner XPT2046 touchscreen calibration |
| Settings | Brightness, dark/light theme, NeoPixel, background auto-scan |

</details>

<div>&nbsp;</div>

<!-- ESP32-DIV --> 
<table>
  <tr>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/52e5be67-9dc7-4b08-bd2a-0a4e4235cf9d" alt="ESP32-DIV Beta" style="width: 1920px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v2</p>
    </td>    
  </tr>
</table>

<table>
  <tr>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/466ffd1b-9807-47ce-b221-5a6bffc1aa7d" alt="ESP32-DIV Beta" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV Beta</p>
    </td>    
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/fd8ba7d9-0409-4180-af42-a3e6e82b29b3" alt="ESP32-DIV v1" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v1</p>
    </td>
  </tr>
</table>

<div>&nbsp;</div>

<!-- Hardware Overview --> 
## 🔧 Hardware Overview

ESP32DIV consists of two boards:

### 🧠 Main Board
- **ESP32-S3** – Main microcontroller with Wi-Fi and BLE
- **ILI9341 TFT Display** – 2.8" UI display
- **LF33** – 3.3V regulator
- **IP5306** – Lithium battery charging and protection
- **CP2102** – USB-to-serial for flashing
- **PCF8574** – I/O expander for buttons
- **SD Card Slot** – Stores logs and captured signals
- **Push Buttons** – Navigation and interaction
- **Antenna Connector** – External antenna support
- **WS2812 NeoPixels** - Giving better feedback
- **Buzzer** - It shares a GPIO with the battery voltage divider, so using it is optional.

### 🛡️ Shield
- **3x NRF24 Modules** – 2.4GHz jamming and spoofing
- **1x CC1101 Module** – Sub-GHz jamming and replay
- **Multiple antennas** - Extended range
- **IR Transceiver** - Capture & replay IR remotes

<div>&nbsp;</div>

<table>
  <tr>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/0aeca1bb-9023-43a0-9f62-f89ced53098f" alt="ESP32-DIV Beta" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v2 Main Board</p>
    </td>    
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/bbfa2c55-02e0-4795-b003-fde06f2d64d9" alt="ESP32-DIV v1" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v2 Shield</p>
    </td>
  </tr>
</table>

<table>
  <tr>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/b4e3ad5e-4f43-4c08-ae33-d713be0a3855" alt="ESP32-DIV Beta" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v1 Main Board</p>
    </td>    
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/21f10c62-5e6c-4565-8b86-7b89e24680c3" alt="ESP32-DIV v1" style="width: 600px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">ESP32-DIV v1 Shield</p>
    </td>
  </tr>
</table>


<div>&nbsp;</div>

<!-- License --> 
## :warning: License
 
Distributed under the MIT License. See LICENSE.txt for more information.




<!-- Support & Contributions -->
## Support & Contributions

- 💬 Found a bug or have a feature request? Open an [Issue](https://github.com/cifertech/ESP32-DIV/issues)
- ⭐ Like the project? Star the repo!
- 🛠 Want to contribute? Fork it and submit a pull request.
‎


<!-- Contact -->
## Contact 

- Support me on Patreon [patreon.com/cifertech](https://www.patreon.com/cifertech)
- CiferTech - [@X](https://twitter.com/techcifer) - CiferTech@gmali.com
- Project Link: [https://github.com/cifertech/ESP32-DIV](https://github.com/cifertech/ESP32-DIV)

 

---

## 简体中文汉化版（本分支 `zh-cn-v1.7.2`）

本分支在官方 v1.7.2 基础上提供 ESP32-DIV V2 的完整简体中文界面与中英文切换，所有汉化内容见 [`zh_cn/README.md`](zh_cn/README.md)。
可直接烧录的固件：`zh_cn/release/`；编译烧录说明：[`zh_cn/docs/BUILD_FLASH.md`](zh_cn/docs/BUILD_FLASH.md)。
