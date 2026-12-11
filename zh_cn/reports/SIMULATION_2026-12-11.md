# 主机模拟与整固件仿真报告（2026-12-11）

验证对象：提交 `9df3c368f064aca90c2338e03beb492331cd318b`，分支 `zh-cn-v1.7.2`，用于 beta.2 验收。
对照对象：仓库内官方 ESP32-DIV V2 v1.7.2 合并固件。本次未连接、刷写或测试真机。

## 结论

| 范围 | 结果 | 依据 |
| --- | --- | --- |
| 主机端翻译与绘制测试 | **PASS** | 981 个精确项、85 个模板，失败数 0 |
| 中英文预览复现 | **PASS** | 9 组、18 张图片与已提交预览逐像素一致 |
| QEMU 整固件启动 | **PARTIAL** | 官方与汉化镜像均加载到入口后断言并反复重启，未进入菜单 |
| 实际屏幕、触摸及无线等外设 | **NOT VERIFIED** | 本次仿真不具备对应完整外设模型 |
| 真机启动与功能兼容性 | **NOT VERIFIED** | 尚未进行真机验证 |

## 主机端测试

环境为 Windows x64、MSVC 19.51，使用 `/std:c++17 /utf-8 /EHsc /O1` 编译。
测试使用本提交原始 `I18n.cpp`、`TftCn.cpp`、`zh_data.cpp` 和 `zh_cn/test/host/` 下的模拟屏及测试源码；未为通过测试修改运行时代码。
TFT_eSPI 原生字体用于主机模拟，主机测试可执行文件的调用形式如下（从仓库根目录运行，程序放置于当前目录时）：

```text
test_i18n.exe zh_cn/reports/effective_dict.tsv width_lint.txt
```

| 项目 | 核实结果 |
| --- | --- |
| 人工维护的翻译条目 | 1,044 |
| 相邻字符串字面量自动组合条目 | 22 |
| 有效词条 | **1,066 = 1,044 + 22 = 981 + 85** |
| 精确字典项与格式模板测试 | **981 + 85，通过；failures = 0** |
| 字库字符数 | 896 |
| 宽度检查 | 84 条译文比英文更宽；属于需复查的排版项目 |

`996 / 1,365` 是已有报告中的疑似界面字符串翻译覆盖统计，与有效字典总条目数不同；本次未重新运行源码覆盖扫描。
三条超过旧版 8 捕获上限的 RFID 模板分别包含 **16、24、16** 个占位符；本提交将捕获数组和边界检查统一为 `kMaxCaps = 24`，上述模板已纳入通过的测试。
主机渲染器重新生成了 9 组中英预览，共 18 张，与 `zh_cn/preview/` 内已提交图片逐像素一致；这些图片**不是真机截图**。

## QEMU 工具与运行方式

使用 Espressif Win64 `esp_develop_9.2.2_20260417` 的 `qemu-system-xtensa.exe`，机器类型为 `esp32s3`。
归档文件：`qemu-xtensa-softmmu-esp_develop_9.2.2_20260417-x86_64-w64-mingw32.tar.xz`。
已核对归档 SHA256：`3c483d77f5350a568df1faf4d8dbc82c95d6bc2b826d0d4be910485e0a68ca2a`。

分别读取以下镜像，在临时目录生成 4 MB 的 Flash 副本：保留原始镜像字节，末尾用 `0xFF` 补齐，原始固件不变。

- 官方：`docs/firmware/ESP32-DIV-v2-v1.7.2-merged.bin`。
- 汉化：`zh_cn/release/ESP32-DIV-v2-zh-CN-v1.7.2-merged.bin`。

在对应临时目录中，以相对文件名执行以下命令；`flash.bin` 为该案例的临时副本：

```text
qemu-system-xtensa.exe -machine esp32s3 -m 8M -drive file=flash.bin,if=mtd,format=raw -snapshot -nographic -monitor none -nic none
```

`-snapshot` 使用临时写入层，`-nic none` 关闭模拟网络。2 MB PSRAM 对照仅将 `-m 8M` 改为 `-m 2M`，Flash 大小仍为 4 MB。

## 整固件启动观察

| 镜像 | PSRAM | 观察时长 | 串口日志结果 |
| --- | --- | --- | --- |
| 官方 v1.7.2 | 8 MB | 15 秒 | ROM 加载、入口、断言、重启循环 |
| 汉化 beta.2 | 8 MB | 15 秒 | ROM 加载、入口、断言、重启循环 |
| 官方 v1.7.2 | 2 MB | 8 秒 | 同样的入口后断言与重启模式 |
| 汉化 beta.2 | 2 MB | 8 秒 | 同样的入口后断言与重启模式 |

四个案例均打印 `entry 0x403c98d4`，随后出现断言输出；官方地址为 `0x42097c86`，汉化地址为 `0x42099626`，均含 `<cached disabled>:328`，随后反复重启。
四个案例均由测试运行器在设定时长结束后停止；退出码 1 不能单独作为 QEMU 自身崩溃的依据。
本次未观察到进入菜单的证据。断言根因为 **UNKNOWN**；地址差异不能证明汉化引入故障，官方对照同样失败也不能证明汉化在真机上正常。

## 仿真边界与后续验收

[Espressif QEMU 支持说明](https://github.com/espressif/esp-toolchain-docs/blob/main/qemu/README.md)明确列出 Wi-Fi、Bluetooth、通用 SPI 和 I²C 等未模拟。
ILI9341 / XPT2046，以及 NRF24、CC1101、RFID 等实际外设，不能凭本次 CPU 与启动仿真完成验收；相关结果均为 **NOT VERIFIED**。
主机测试只证明所测翻译、模板匹配和模拟绘制行为；未证明真机启动、触摸操作、NVS 跨重启保存或原版硬件功能兼容性。

下一步需在 ESP32-DIV V2 真机备份原固件后，检查启动、18 张预览对应页面、长文本、语言切换与重启保存，再逐项记录实际外设测试结果。
继续保留[编译与测试报告](BUILD_TEST_REPORT.md)中的已知限制；beta.2 应保持 **Pre-release**，不得据此报告标记正式稳定版。
