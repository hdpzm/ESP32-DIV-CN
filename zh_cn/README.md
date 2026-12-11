# ESP32-DIV 简体中文汉化版（V2 硬件）

基于官方 [cifertech/ESP32-DIV](https://github.com/cifertech/ESP32-DIV) **v1.7.2**（上游提交 `90f7967`）。
独立分支：`zh-cn-v1.7.2`。官方源码保持原样，只在 13 个文件里改了约 110 行并新增 1 个 `partitions.csv`（见 `patches/`）。

![中英对照](preview/overview_en_vs_zh.png)

## 特性

- 主菜单、全部子菜单、设置、按钮与操作提示、状态/错误信息、文件管理、关于/启动界面、终端日志等全部可显示中文。
- **设置 → 语言**：简体中文 / English 随时切换，保存在 NVS（不依赖 SD 卡），重启保留。默认中文。
- 英文模式下 ASCII 文本仍走 TFT_eSPI 原生字体与原绘制函数（与官方相同的渲染路径）。
- 不改硬件定义、不新增任何无线功能，只做显示层汉化。
- 保留原界面布局：10px / 12px 中文点阵按原文本行高自动选择并垂直居中。
- 资源与功能代码分离：翻译在 `lang/`，字库由脚本从翻译表自动裁剪，运行时代码在 `ESP32-DIV/src/zh_cn/`。

## 目录

| 路径 | 内容 |
|---|---|
| `release/` | 可直接烧录的 V2 中文固件：`*-merged.bin`（整包，烧录到 0x0）、`*.bin`（仅应用，0x10000 / SD 更新）、`SHA256SUMS.txt` |
| `lang/parts/*.txt` | **翻译源文件**（`English => 中文`，按模块分文件） |
| `lang/zh-CN.tsv` | 由 parts 合并生成的字典 |
| `lang/extra_chars.txt` | 额外收录的常用汉字（让中文 SSID/文件名能显示） |
| `font/` | 字库：`esp32div-zh-12px-subset.hex`、`esp32div-zh-10px-subset.hex`（裁剪后的字形）、`fetch_font.sh`（下载 OFL 授权的 Fusion Pixel 源字体）、`OFL-FusionPixel.txt` |
| `tools/` | `extract_strings.py`（扫描未翻译字符串）、`build_tsv.py`、`gen_i18n.py`（生成固件资源）、`setup_env.sh`、`build.sh` |
| `patches/0001-zh-cn-integration.patch` | 独立汉化补丁（对官方源码的全部修改，不含 `src/zh_cn/`） |
| `preview/` | 中英文界面预览图（见下方说明） |
| `reports/` | 编译测试与内存占用报告、宽度检查结果 |
| `test/host/` | 主机端单元测试与预览渲染器（不需要硬件） |
| `docs/` | 编译烧录说明、官方更新后的迁移教程 |

## 文档

- [编译与烧录说明](docs/BUILD_FLASH.md)
- [官方固件更新后的汉化迁移教程](docs/MIGRATION.md)
- [编译测试及内存占用报告](reports/BUILD_TEST_REPORT.md)

## 重要说明（请先读）

1. **没有在真机上验证。** 云端没有 ESP32-DIV 硬件，QEMU 连官方原版固件都无法启动（PSRAM/协处理器模拟限制）。已验证的是：编译与链接通过、BIN 的分区表/引导程序与官方逐字节一致、主机端单元测试、主机端渲染预览。首次刷机请先备份，并保留官方固件以便回退。
2. **预览图不是真机截图。** 它们由 `test/host/preview.cpp` 用与固件相同的 `TftCn`/`I18n` 源码、TFT_eSPI 原生字体和固件原图标渲染，屏幕布局代码按固件原坐标复刻，用来检查溢出与对齐。
3. 通过 `snprintf`/字符串拼接生成、且不匹配任何字典项或格式模板的动态文本仍会显示英文（例如部分日志行）。可用 `tools/extract_strings.py --missing` 查看并补充翻译。
4. 字库只收录翻译表用到的字和约 550 个常用字，其余汉字显示为 `?`。可在 `lang/extra_chars.txt` 里加字，每个字约占 44 字节 Flash。
5. 本固件与官方一样，仅供学习研究，只能用于你自己的设备或获得授权的测试。

## 许可

上游 MIT。字库 Fusion Pixel Font © TakWolf，SIL OFL 1.1（见 `font/OFL-FusionPixel.txt`）。
