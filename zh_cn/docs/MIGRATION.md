# 官方固件更新后的汉化迁移教程

汉化被拆成三块，迁移时只有第 2 块需要关注：

| 块 | 位置 | 跟官方的关系 |
|---|---|---|
| 1. 运行时与字库 | `ESP32-DIV/src/zh_cn/`、`zh_cn/` | 官方没有这些文件，**不会冲突**，原样复制即可 |
| 2. 接入点 | 官方源码里约 110 行修改 | 用 `apply_integration.py` 自动重打；个别锚点失效时手工处理 |
| 3. 翻译 | `zh_cn/lang/parts/*.txt` | 只需给**新增**的英文字符串补翻译 |

## 流程（以官方发布 v1.8.0 为例）

```bash
# 0. 在你的汉化仓库里，添加官方为 upstream
git remote add upstream https://github.com/cifertech/ESP32-DIV.git
git fetch upstream --tags

# 1. 从官方新版本拉出新的汉化分支
git checkout -b zh-cn-v1.8.0 v1.8.0            # 或官方 main 的某个提交

# 2. 把汉化资源带过来（只含你自己的文件，不会冲突）
git checkout zh-cn-v1.7.2 -- zh_cn ESP32-DIV/src/zh_cn

# 3. 重新接入（幂等；会逐条打印 ok / skip / MISSING）
python3 zh_cn/tools/apply_integration.py ESP32-DIV
```

### 处理 `MISSING`

`apply_integration.py` 的每一条修改都是“锚点文本 → 新文本”。出现 `MISSING` 说明官方改动了那一行：

1. 在新版源码里找到对应位置（输出里有锚点前 70 个字符，可直接 `grep`）。
2. 按照脚本里同一条的“新文本”手工改一下，再把脚本里的锚点更新（保持脚本可用）。
3. 接入点只有这几类，规律很简单：
   - `extern TFT_eSPI tft;` → `extern TftCn tft;`（以及对应 `#include "src/zh_cn/TftCn.h"`）；
   - 主文件里 `TFT_eSPI tft = TFT_eSPI();` → `TftCn tft;`，`setup()` 开头调用 `i18n::begin();`；
   - 自己做“按词换行 / 截断加省略号”的函数：入口处先 `i18n::tr(...)` 翻译再测量；
   - 设置页多一行“语言”。

也可以用补丁：`git apply --3way zh_cn/patches/0001-zh-cn-integration.patch`，冲突时按冲突标记处理。

## 4. 补翻译

```bash
python3 zh_cn/tools/extract_strings.py --missing      # 列出新版里还没有译文的英文字符串
```

输出形如 `rfid.cpp:1881<TAB>文本`。注意：

- 纯技术词（协议名、设备名、关键字、CSV 表头、HTML）保持英文，不用翻。
- C 里相邻的字符串字面量会被编译器合并（`"a" "b"`）。工具按**片段**翻译，再自动拼成合并后的整串，所以只需翻每一行片段。
- 含 `%d %s %u` 等的字符串按原样写，译文里占位符**顺序和类型必须与英文一致**；`\n` 写成 `\n`。
- 太长的句子宁可拆短，屏幕只有 240 像素宽。

把翻译追加到 `zh_cn/lang/parts/` 下的 `.txt`（新建一个 `08_vX.Y.Z.txt` 也行），格式：

```
New English text => 新的中文
```

## 5. 重新生成并编译、自测

```bash
./zh_cn/tools/build.sh --regen                  # 合并翻译 → 生成字典/字库 → 编译 → 产出 BIN
zh_cn/test/host/run_tests.sh                    # 字典往返 + 宽度检查（报告 reports/width_lint.txt）
zh_cn/test/host/build_preview.sh                # 重新渲染预览图
```

要看：
- `reports/width_lint.txt` 里是否出现新的 `WIDE`（中文比英文更宽，可能溢出，换个短译法）；
- 编译输出里的体积是否仍低于应用分区上限（1,966,080 字节）。

## 6. 官方改了分区表/板型/库版本怎么办

- 官方若换了 Arduino-ESP32 核心版本或依赖库版本：同步修改 `zh_cn/tools/setup_env.sh` 与 `docs/BUILD_FLASH.md` 里的版本表。
- 官方若改了分区表：删除或同步 `ESP32-DIV/partitions.csv`（`apply_integration.py` 只在文件不存在时创建它）。
- 官方若换了屏幕库（例如不再用 TFT_eSPI）：`TftCn` 需要按新库改写，这是唯一需要真正写代码的情形；`I18n`/字典/字库不受影响。

## 7. 发布前检查清单

- [ ] `apply_integration.py` 没有 `MISSING`
- [ ] `extract_strings.py --missing` 里没有新增的**句子级**漏译
- [ ] `run_tests.sh` 全部通过（failures=0）
- [ ] 编译通过，体积余量 > 0
- [ ] 合并包的引导程序/分区表与官方一致（`reports/BUILD_TEST_REPORT.md` 里有比对方法）
- [ ] **真机**走一遍：主菜单、各子菜单、设置里切换语言、SD 文件管理、一个带长说明的 RFID 页面
