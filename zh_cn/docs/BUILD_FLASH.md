# 编译与烧录说明（ESP32-DIV V2 中文版）

## 一、直接烧录（推荐）

固件在 `zh_cn/release/`：

| 文件 | 用途 |
|---|---|
| `ESP32-DIV-v2-zh-CN-v1.7.2-merged.bin` | 整包（引导程序 + 分区表 + 应用），**烧到 0x0** |
| `ESP32-DIV-v2-zh-CN-v1.7.2.bin` | 仅应用，烧到 0x10000，或放到 SD 卡根目录改名 `firmware.bin` 用设备自带“SD 更新”升级 |

引导程序、分区表、boot_app0 与官方 v1.7.2 V2 整包**逐字节相同**，所以可直接从官方固件升级，也可随时刷回官方固件。

校验：`sha256sum -c SHA256SUMS.txt`

### 方法 A：esptool（命令行）

```bash
pip install esptool
# 整包（首次或想完整恢复）
esptool.py --chip esp32s3 --baud 460800 write_flash 0x0 ESP32-DIV-v2-zh-CN-v1.7.2-merged.bin
# 仅更新应用（保留 NVS 里的设置）
esptool.py --chip esp32s3 --baud 460800 write_flash 0x10000 ESP32-DIV-v2-zh-CN-v1.7.2.bin
```

板子进不了下载模式时：按住 BOOT 再插 USB（或按 RESET），端口是设备管理器里的 CP210x / USB 串口。

### 方法 B：官方 Flash Download Tool / 网页烧录

- 仓库自带 `tools/flash_download_tool_3.9.5.zip`：芯片选 ESP32-S3，加载 merged.bin，地址填 `0x0`。
- 官方网页烧录（cifertech.github.io/ESP32-DIV）只烧官方固件，不能烧本固件；如需网页烧录，可参考 `docs/manifest.json` 自行托管。

### 方法 C：SD 卡更新

1. 把 `ESP32-DIV-v2-zh-CN-v1.7.2.bin` 复制到 SD 卡根目录，改名为 `firmware.bin`。
2. 设备里：工具 → 固件更新 → SD 更新 → 点开始。

### 烧录后

- 默认中文；**设置 → 语言** 可切换 English / 中文（保存后重启仍保留）。
- 若触摸不准：工具 → 触摸校准。

### 回退官方固件

用同样方法烧录 `docs/firmware/ESP32-DIV-v2-v1.7.2-merged.bin`（官方）到 0x0。

## 二、自己编译

### 1. 环境（Linux / macOS / WSL）

```bash
# 需要: arduino-cli, git, unzip, python3
./zh_cn/tools/setup_env.sh
```

它会安装与官方 v1.7.2 一致的工具链并拉取依赖库：

| 项 | 版本 |
|---|---|
| Arduino-ESP32 core | **2.0.10**（IDF 4.4.5） |
| TFT_eSPI | 仓库自带 `Libraries/TFT_eSPI-master.zip`，并使用 `Libraries/User_Setup v2.h` |
| SmartRC-CC1101-Driver-Lib | 仓库自带 zip |
| NimBLE-Arduino | 1.4.2 |
| arduinoFFT | **1.6.1**（需要旧版 `arduinoFFT` 类 API） |
| ArduinoJson | 6.21.5（v6 API） |
| RF24、Adafruit_BusIO、Adafruit_PN532、IRremoteESP8266、PCF8574_library、XPT2046_Touchscreen、rc-switch | 当前版本 |

Windows 用户用 Arduino IDE 也可以：按上表安装，开发板选 ESP32S3 Dev Module，参数见下。

### 2. 编译参数

```
FQBN: esp32:esp32:esp32s3:PartitionScheme=min_spiffs,FlashSize=4M,PSRAM=enabled,FlashMode=qio,CPUFreq=240
```

`ESP32-DIV/partitions.csv`（与官方分区表一致，app 1920 KB ×2）会被自动使用。`BoardConfig.h` 默认就是 V2，无需修改。

### 3. 编译

```bash
./zh_cn/tools/build.sh            # 产物在 zh_cn/release/
./zh_cn/tools/build.sh --regen    # 先根据翻译表重新生成字典与字库（需要 python3 与字体源）
```

重新生成字库前先运行 `zh_cn/font/fetch_font.sh` 下载字体源（OFL）。

### 4. 修改翻译

1. 编辑 `zh_cn/lang/parts/*.txt`（每行 `English => 中文`；`\n` 表示换行；`%d`、`%s` 等占位符顺序必须与英文一致）。
2. 想加常用汉字：写进 `zh_cn/lang/extra_chars.txt`。
3. `./zh_cn/tools/build.sh --regen`
4. 主机端自测（不需要硬件）：`zh_cn/test/host/run_tests.sh`、`build_preview.sh`（需要 g++、Pillow，并设置 `TFT_ESPI_DIR` 指向 TFT_eSPI 库目录）。

### 体积余量

应用分区上限 1,966,080 字节，当前 1,830,557 字节（93%）。每多收录一个汉字约 +44 字节。
