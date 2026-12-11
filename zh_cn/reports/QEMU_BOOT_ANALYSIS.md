# QEMU 完整固件启动失败 — 根因分析

日期：2026-12-11　分支：`zh-cn-v1.7.2`　分析基线：`a115eb8`（固件源码与 `f35f934` 相同）；**第 2 项的修复已并入发布固件，见第 3 节**
工具：Espressif QEMU **`esp_develop_9.2.2_20260417`**（Linux x86_64，与上一轮报告使用的是同一版本），`-machine esp32s3`，
`xtensa-esp32s3-elf-gdb`，Arduino-ESP32 2.0.10 / IDF 4.4.5 源码对照。**未连接真机。**

## 结论（先看这里）

“官方与汉化镜像都断言并重启”不是一个问题，而是**依次出现的几个问题**，前面的挡住了后面的。
**没有一个能归因于汉化改动**：官方原版镜像与官方源码重编版在同样条件下行为与汉化版逐点一致。

| # | 现象 | 直接原因 | 性质 | 对汉化固件的影响 |
|---|---|---|---|---|
| 1 | `assert … startup.c:328`，`entry 0x403c98d4` 之后立刻重启（官方 `0x42097c86`、汉化 `0x42099626`） | 应用启动第一步 `esp_flash_init_default_chip()` 返回 `0x108`：固件按 **QIO** 配置要把 Flash 的 QE 位写成 1，QEMU 4 MB 镜像对应的 **GD25Q32 模型不处理 `WRSR2(0x31)`/`RDSR2(0x35)`**，回读不一致 | **模拟器缺陷（Flash 型号选择）**，非固件问题 | 无。把镜像补到 16 MB（QEMU 改用 ISSI IS25LP128，QE 位有模拟）即越过 |
| 2 | `Guru Meditation … Coprocessor exception`，PC 在 `readBatteryVoltage()`（官方 `0x42039b68`、汉化 `0x4203a394`） | 全局变量 `float currentBatteryVoltage = readBatteryVoltage();`（`ESP32-DIV.ino:825`，**官方 v1.7.0/v1.7.2 就有**）在 **C++ 全局构造阶段**使用 FPU；此时 FreeRTOS 调度器未启动，QEMU 里 `CPENABLE=0`，IDF 对“线程外的协处理器异常”直接 panic | **上游固件的写法 + 模拟器的复位状态**；真机行为**未验证** | 官方同样触发。**已按要求在发布固件中修复**（把浮点/ADC 调用移出静态初始化），见第 3 节 |
| 3 | `Core 1 panic'ed (IntegerDivideByZero)`，调用链 `ledc_get_freq` | `ledcSetup()` 配置背光 PWM 后读回分频寄存器；**QEMU 没有 LEDC 模型**，寄存器写入读回恒为 0 → 除零 | **模拟器缺陷（缺外设）** | 无 |
| 4 | `assert … bt.c:1294 (select_src_ret && set_div_ret)`，在 `NimBLEDevice::init → esp_bt_controller_init` | 蓝牙控制器的低功耗时钟选择访问 BT/调制解调器硬件，QEMU 不模拟 | **模拟器缺陷（无蓝牙控制器）** | 无 |

走到第 4 步时固件已打印：`[boot] start`、版本横幅、`SD Card detected`、`[PCF8574] not found … PCF8574 buttons unavailable`（I²C 缺失但**固件正确降级**）、`[ble] init begin`。
**QEMU 无法在不改动固件/模拟器的前提下进入菜单，也无法显示屏幕**；这是模拟器能力边界，不是“启动测试通过”。

## 1. 复现矩阵（同一版 QEMU 20260417，无任何干预）

| 镜像 | PSRAM `-m` | 结果 |
|---|---|---|
| 官方 v1.7.2 合并包（4 MB） | 8M / 2M | `assert … 0x42097c86 … :328` |
| 汉化合并包（4 MB） | 8M / 2M | `assert … 0x42099626 … :328` |
| 官方 v1.7.2（补到 16 MB） | 8M / 2M | Flash、PSRAM 初始化通过 → `Coprocessor exception` |
| 汉化（补到 16 MB） | 8M / 2M | 同上 |
| 官方源码用本环境重编（16 MB） | 8M | 同上 |

与此前报告中的数字（`0x42097c86` / `0x42099626` / `:328`）完全一致，因此**用的是同一个失败**。PSRAM 的 2 MB 与 8 MB 结果相同，**PSRAM 不是原因**。

## 2. 第 1 步：为什么是 `startup.c:328`

1. **用错符号文件会得出错误结论。** 仓库里的 `tools/esp32s3/ESP32-DIV.ino.elf` 的 SHA-256 是 `62f3d2f6…`，而官方 v1.7.2 镜像里记录的 ELF 是 `6ee7907a…`，**二者不是同一次构建**。用它反查 `0x42097c86` 得到 `r_emi_em_base_init`（蓝牙库函数）是**无效结论**，不能采信。本分析改用自己编译、SHA 与镜像内记录一致的 ELF（`build-base`/`build-final` 均已核对）。
2. `gdb` 在 `__assert_func` 回溯：`do_core_init()` → `startup.c:328`，IDF 4.4.5 源码该行是 `assert(flash_ret == ESP_OK)`（`flash_ret = esp_flash_init_default_chip()`）。断言文本显示 `<cached disabled>` 是因为 Flash 缓存此时关闭，读不到文件名字符串。
3. `esp_flash_init_default_chip()` 返回 `0x108`。逐层确认：读芯片 ID（`0xC84016`=GD25Q32）、芯片探测、读容量都成功；失败的是 `chip_drv->set_io_mode()`（`spi_flash_chip_gd_set_io_mode` → `spi_flash_common_set_io_mode`）：它先 `RDSR2`、再 `WREN`+`WRSR2` 把 QE 置位、再 `RDSR2` 回读，回读与期望不符 → `ESP_ERR_FLASH_NO_RESPONSE`，因为已处于四线模式不会被当作可忽略。
4. QEMU 的 `m25p80` 跟踪（`qemu_logs/03_…`）：`0x31`（WRSR2）之后的数据字节 `0x02` 被当作**新命令** `0x2`，`0x35` 之后的读取没有数据——这个发行二进制里的 GD25Q32 模型表现为没有实现 GigaDevice 的 QE 位读写（QEMU 源码主干 `m25p80.c` 里有 GD 的 QE 处理，可能是版本差异，**未验证**）。
5. QEMU 按**镜像大小**选 Flash 型号（`hw/xtensa/esp32s3.c`：2 MB→`w25x16`，4 MB→`gd25q32`，8 MB→`gd25q64`，16 MB→`is25lp128`）。补到 16 MB 后换成 ISSI 模型（其 QE 位在 QEMU 中有模拟），**未改动的官方发行镜像**即通过这一步。这是测试配置问题，不是固件问题；固件里的 `FlashMode=qio` 与官方一致，不应为迁就模拟器修改。

## 3. 第 2 步：协处理器异常（FPU 在全局构造阶段）

- 回溯：`readBatteryVoltage() utils.cpp:489 ← do_global_ctors() startup.c:201 ← start_cpu0_default()`。出错指令是 `ufloat.s f0,a2,0`——16 次 ADC 采样循环后第一条浮点指令。官方发行镜像在 `0x42039b68` 处字节为 `00 02 da`，即同一条指令，前面是同样的 `bnez` 循环，**官方镜像本身就走到这里**。
- `EXCCAUSE=4` 是 IDF 自己写入的 `PANIC_RSN_COPROCEXCEPTION`：`xtensa_vectors.S:_xt_coproc_exc` 在 `XT_RTOS_CP_STATE` 返回 0（调度器未运行，`port_xSchedulerRunning==0`）时走 `.L_xt_coproc_invalid`：“Co-processor exception occurred outside a thread (not supported)”。Arduino 的 SDK 配置没有 `CONFIG_FREERTOS_FPU_IN_ISR`。
- `CPENABLE` 在 QEMU 里自 bootloader 入口、应用入口到 `do_global_ctors` 全程为 0，固件 ELF 中只有协处理器异常处理与上下文切换代码写 `CPENABLE`，启动路径没有人开启它。
- **对照实验 A（只改测试手段）：** 在 bootloader 入口用 gdb 预置 `CPENABLE=1`，官方镜像与汉化镜像都越过全局构造，打印出固件自己的 `[boot] start`。
- **对照实验 B（改固件）：** 把该全局变量改成 `= 0.0f` 并在 `setup()` 开头赋值，**不预置 CPENABLE**，协处理器异常消失，固件进入 `setup()` 并打印横幅。证明该异常的**唯一**触发点就是这个静态初始化。
- **已并入发布固件（按要求）：** `ESP32-DIV.ino` 的 `currentBatteryVoltage` 现为 `= 0.0f`，`setup()` 中 `Serial.begin`、`delay(50)`、`[boot] start`、`i18n::begin()` 之后立即 `currentBatteryVoltage = readBatteryVoltage();`。发布 BIN 已重新编译，SHA256 已更新（`release/SHA256SUMS.txt`）。对**新发布镜像**的纯净 QEMU 运行（无 gdb、无任何干预）：协处理器异常消失，下一个失败是第 3 步的 LEDC 除零（`qemu_logs/06_…`）；仅绕过 LEDC 时走到第 4 步，打印横幅后因无蓝牙控制器断言（`qemu_logs/07_…`）。

### 这次改动的依据、风险与真机影响——**真机效果 UNKNOWN**

- 依据：IDF 4.4.5 源码（`xtensa_vectors.S`）明确“线程外的协处理器异常不支持”，Arduino 的 SDK 配置未启用 `CONFIG_FREERTOS_FPU_IN_ISR`；该写法自上游 v1.7.0 起就存在。把浮点和 ADC 调用移到调度器已运行的 `setup()` 里是对这一限制的防御性修复。
- 行为差异（仅此一处）：电池电压的**首次读取时机**，从“C++ 静态初始化时（Arduino 初始化之前）”改为 `setup()` 开头。`currentBatteryVoltage` 的所有使用点（菜单重绘、状态栏、关于页）都在 `setup()` 之后；状态栏后台任务在 `setup()` 稍后才启动，此时变量已是真实读数。`readBatteryVoltage()` 的内容未改。
- **不能保证的事：** 我**无法在云端确认**真机在原写法下是否真的会崩溃（官方固件被广泛使用，QEMU 对 `CPENABLE` 复位值的模拟可能与真机不同）。因此这次改动**不是**“已证实修复了真机故障”，只是“消除了一个 IDF 明确不支持的用法，并在 QEMU 中验证消除了对应的 panic”。若真机上官方写法本来就正常，这个改动应当也正常，但**需要真机确认首次电池读数/ADC 衰减设置没有变化**。
- 回退：把 `ESP32-DIV.ino` 里这两处还原（`apply_integration.py` 中对应的两条锚点编辑），重新编译即可。

## 4. 第 3、4 步

- **LEDC**：在 `ledc_get_freq` 处用 gdb 往 LEDC 定时器寄存器 `0x600190a0` 写入 `0x1234` 再读回，得到 `0x00000000`——QEMU 未实现该寄存器（真机会读回写入的位）。`ledc.c:783` 为 `… / precision / clock_divider`，`clock_divider=0` → ROM 除零。干预方式：在 `ledc_get_freq` 直接 `return 5000`（标称频率）。
- **BLE**：`bt.c:1294 assert(select_src_ret && set_div_ret)`；Espressif 的 QEMU 支持说明明确列出 Bluetooth/Wi-Fi 未模拟。这是 `[ble] init begin` 之后的第一个无法绕过的点。

## 5. QEMU 外设模型缺口（对应“屏幕、触摸、SD、无线及其他外设”）

QEMU 20260417 `esp32s3` 的 MMIO 映射（`qemu_logs/04_…`）只有：UART×3、SPI1(Flash)、GPIO、IOMUX、eFuse、RTC_CNTL、TIMG×2、SYSTIMER、RMT、SDMMC、TWAI、RNG、USB-Serial-JTAG、AES/SHA/RSA/DS/HMAC/XTS-AES、GDMA、时钟、中断矩阵、PMS。

| ESP32-DIV V2 外设 | 依赖的 SoC 模块 | QEMU | 对验证的影响 |
|---|---|---|---|
| ILI9341 屏幕 | SPI2（HSPI） | **无** | 无画面，无法截图；`tft.init()` 对未映射寄存器的读写不会崩溃但没有输出 |
| XPT2046 触摸 | SPI（共享总线）+ GPIO 中断 | **无**（SPI2/3） | 无法注入触摸 |
| PCF8574 按键 | I²C | **无** | 固件打印 `PCF8574 buttons unavailable` 并降级 |
| 背光 PWM | LEDC | **无** | 除零（见第 3 节） |
| 电池 ADC | SAR-ADC | **无** | 读数无意义 |
| SD 卡 | SPI2/SDMMC | SDMMC 有控制器模型，但固件走 SPI；无卡 | 固件输出 `SD Card detected`，**不可信**，不代表读卡正常 |
| CC1101 / NRF24×3 / PN532 / GPS UART | SPI 外设 / UART | 外设芯片本身**无模型** | 子菜单功能无法验证 |
| Wi-Fi / 蓝牙 / 红外(RMT) | 无线电、RMT | 无线电**无**；RMT 有寄存器模型但无 IR 器件 | 无法验证 |

因此**主机预览不是外设仿真**，也不能替代真机；本文件的 QEMU 结果只证明：编译产物的 ROM→引导程序→应用启动、分区/NVS 初始化、`i18n::begin()` 和字典查表在真实固件里被执行。

## 6. 汉化代码在真实固件里确实被执行（QEMU + gdb）

- `i18n::begin()`（`I18n.cpp:14`）在 `setup()` 开头被调用，返回后 `s_lang=1`（默认中文，NVS 无记录时取默认值）。
- `i18n::translate()` 在固件中被调用并返回字典池内的译文（例如对 `"by "` 返回 `kPool+767` 处的 UTF-8 `作者 `），其余未收录字符串返回空，按英文显示。
- 官方源码重编版与汉化版在相同干预下输出同样的启动日志（`[boot] start` → 横幅 → `SD Card detected` → `PCF8574 not found` → `[ble] init begin` → `bt.c:1294`），**汉化层没有引入新的启动期失败**。
- 这不等于屏幕上显示正确：渲染正确性只有主机渲染器（`test/host`）和真机能验证。

## 7. 复现方法

```bash
cd zh_cn/test/qemu
python3 make_image.py ../../release/ESP32-DIV-v2-zh-CN-v1.7.2-merged.bin /tmp/zh16.bin   # 补 16 MB，不改原字节
QEMU=/path/to/qemu-system-xtensa ./run_qemu.sh /tmp/zh16.bin 20      # 纯净运行：Coprocessor exception
QEMU=... GDB=xtensa-esp32s3-elf-gdb ./run_qemu_gdb.sh /tmp/zh16.bin build/ESP32-DIV.ino.elf 60 harness.gdb   # 带诊断干预
```

`harness.gdb` 只做两件事：预置 `CPENABLE`、绕过缺失的 LEDC；**固件镜像不被修改**。

## 8. 仍需真机验证

1. 真机上：电池读数与改动前一致（首次读取时机改到了 `setup()`），启动正常；并（可选）用官方 v1.7.2 固件确认它在真机上是否本来就能通过全局构造阶段。
2. 屏幕显示、触摸、PCF8574 按键、背光、SD 卡、CC1101/NRF24/PN532/GPS 等全部外设与子菜单。
3. 语言切换界面与重启后语言保存（NVS）在真机上的实际表现。
4. 中文文本在 ILI9341 上的实际排版（溢出、对齐）。
