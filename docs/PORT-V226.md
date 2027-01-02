# V2.26-dev · 光学景深 HUD 和五页菜单

仅面向 ILCE-7RM3A 固件 1.00。开发候选以本仓库 V2.25 为基础。未写相机、存储卡或更新清单，未进行真机验收。正式下载继续使用 V2.25。

## 本次选择了哪些改动

对照 [R3 v3.7.3 至 v3.7.4 的差异](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/compare/v3.7.3...v3.7.4)，保留本仓库已有的后屏校色、RAW、4:3、LIRO 及 PTP 延迟启用等适配。未引入 macOS 工具的 PR #44。本轮无 FL4、加载器或共享卡文件改动。

| 功能 | 来源 | A7R3A 二次开发 | 本仓库独立实现 |
|---|---|---|---|
| 光学景深 HUD | Jian 的 [PR #46 · e3757f8](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/commit/e3757f8928a09cb34917b9d38a7a712983e6d537) | 沿用只读采样、整数光学计算、绘制及各显示项。重定位 1.00 数据，接入本机启动、取景刷新、关闭与卸载流程 | 读取不完整时立即隐藏上次读数，加入模拟镜头、布局、隐藏与恢复测试 |
| 叠层与配置 | 同一 PR | 给新叠层配备本机双显示缓冲和菜单底图备份。沿用 `dof_hud.pos`、`dof_hud.style`、`dof_hud.mask`、`dof_hud.enable` | 复用既有恢复机制，无单独原创主张 |
| 五页菜单和双语标题 | code11 的 [7d2bc9a](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/commit/7d2bc9a6546d7e177abd44b19b47536d46b6f89e) | 采用五页组织与 AED 动态索引，沿用本机菜单入口 | 构建时检查五页行数、HUD 位置、动态行和功能来源 |
| 版本显示 | 同一提交的版本更新 | 本仓库保留独立版本号 V2.26-dev，启动日志另记 R3 参考版本 v3.7.4 | 无 |

## 机型核对

下表记录离线证据。数据含义来自 [R3 镜头字段说明](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/blob/v3.7.4/docs/FIRMWARE_OFFSETS_V310.md)，本机映射见 [carry_map.json](../tools/carry_map.json)。实际读数仍需镜头和机身验证。

| 字段 | R3A 物理地址 | 核对依据 |
|---|---|---|
| 对焦距离 | `0x04336990` | 两版读取位置 `0x638C27B4` 和 `0x638D1224` 对应的数据基址均取偏移 `0xFC` |
| 放大倍率、焦距 | `0x0462AE24`、`0x0462AE36` | 六处倍率引用一致，焦距在同一块的 `+0x12`，与 Gyroflow 映射一致 |
| 目标光圈 | `0x0465CCC0` | 两版 `us_Iris1` 描述符均为 2 字节，A 版描述符起点 `0x64732674`，后续为 `us_Iris2` |
| APS-C / S35 | `0x0461185C` | 本机已有录像上下文 `+0x1E4` |

## 离线验证

在仓库根目录用 PowerShell 运行以下命令。测试只模拟数据和显示接口，使用实际光学计算与字体绘制代码。

```powershell
$env:SOURCE_DATE_EPOCH='1798858800'
$env:PYTHONUTF8='1'
./build.ps1
python -m ziglang cc -O2 -Werror -Ibuild/src/core -Ibuild/src/modules tools/test_dof.c build/src/core/a7r3_draw_latin4.c -o build/test_dof.exe
./build/test_dof.exe
python -m ziglang cc -O2 -Werror -Ibuild/src/core -Ibuild/src/modules tools/test_dcal.c -o build/test_dcal.exe
./build/test_dcal.exe
```

- 重复构建一致，`build/addon_lut.so` 为 978,364 字节，SHA-256 为 `62ea88bbef8559d56985cc0ebc43dcfbad7d0a0d378e2f22b4d1ab605a5e346a`。强未定义符号 0 个。已检查语言表、4:3、LIRO、版本及模块接入。
- [来源表](FEATURE-ORIGINS.md) 覆盖 164 个具名菜单节点，含原有 153 个节点。节点包括分组和参数，数量不等同于功能数。
- [景深测试](../tools/test_dof.c) 覆盖 50 mm、F4、2 m、全幅和裁切、无穷远、63 个非空选项组合 × 两种位置 × 两种样式 × 两种侧栏状态，以及空选项、四处读取失败和恢复、无焦距、异常光圈、菜单、回放、重置与卸载。布局检查验证边界及非空像素，实际视觉效果待验。
- [后屏校色测试](../tools/test_dcal.c) 覆盖部分模板可用、延迟就绪、异常控制值及恢复。

## 待真机验收

1. 进入 MENU 第七大类，按顺序核对拍摄功能增强 1、拍摄功能增强 2、显示功能增强、功能拓展、拓展菜单设置。应有 6、3、5、6、3 行。检查语言切换、翻页、返回、AED 刷新和原有后屏校色。
2. 第 3 页第 2 项进入“光学景深 HUD”。默认关闭。开启后默认显示焦距、对焦距离和景深范围。检查上下位置、描边与底色，以及超焦距、放大倍率、标尺。
3. 使用电子镜头改变焦距、对焦距离和光圈。50 mm、F4 时全幅超焦距约 20.9 m，裁切模式约 31.3 m。确认半按快门时光圈对应的景深稳定，远处可显示无穷远。
4. 检查 Fn、菜单、回放、无电子触点镜头及休眠时的隐藏与恢复。交替打开波形、白平衡和 FTP 浮窗检查残影。确认配置保存、重启和重置行为。
