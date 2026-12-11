# QEMU 启动诊断工具（不修改固件）

用 Espressif QEMU `esp_develop_9.2.2_20260417`（`esp32s3`）诊断完整固件启动。**这些脚本只调整模拟器状态，不改固件镜像。**
QEMU 不模拟 LEDC、I²C、SPI2/3(HSPI)、ADC、蓝牙/Wi-Fi 无线电，因此完整固件**无法**在 QEMU 中进入菜单；
结论与证据见 `../../reports/QEMU_BOOT_ANALYSIS.md`。

## 用法

```bash
# 1. 准备 16 MB 镜像（QEMU 按镜像大小选 Flash 型号：4MB→GD25Q32(无QE模拟)，16MB→IS25LP128(QE可用)）
python3 make_image.py <merged.bin> out16.bin          # 末尾补 0xFF 到 16 MB，不改动原字节
# 2. 纯净运行（不做任何干预），看串口输出
./run_qemu.sh out16.bin 20
# 3. 带诊断干预运行（绕过缺失的 LEDC 除零；harness.gdb 里预置 CPENABLE 的部分只对官方原版镜像需要），需要 xtensa-esp32s3-elf-gdb 和对应 ELF
./run_qemu_gdb.sh out16.bin build/ESP32-DIV.ino.elf 60 harness.gdb
```
