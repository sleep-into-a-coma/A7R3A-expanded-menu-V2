# A7R3A 拓展菜单 V2.03 修复版

> 适用机型：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`。  
> 其它机型偏移不同，注入器会拒绝注入。  
> **纯 RAM 注入 · 不写 Flash · 不改固件文件 · 拔电池即完全恢复。**

独立开源仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：**GPL-3.0-only**（见 [LICENSE](LICENSE)、[LICENSE.md](LICENSE.md)、[NOTICE.md](NOTICE.md)）。

> **V2.03（2026-12-20，修复版）**：LUT 插件初始化时先执行一次 SD 卡扫描，
> 使原生“切换 LUT 包”列表在首次打开时就列出所有卡上的包（PC 实测两张卡各 6 个、共 12 个）。
> 手动“刷新 SD 卡 LUT 包”仍保留。V2.01/V2.02 的 2112 字节 find-info 和 FSYS PrFILE2
> 扫描修复已验证并保留；内核模块未变。上游 v3.2 的 LUT 菜单仍是逐包切换，
> V1.80 的“全部”合并目录未在本版恢复。PC 端 `test.ps1` 恢复 UTF-8 BOM，
> Windows PowerShell 5.1 可直接解析中文。

## 两个上游项目

本独立版建立在以下两个上游项目之上，特此明确署名：

1. **核心菜单与功能上游**：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)  
   `v3.2-5-g1e1b18d`，commit `1e1b18d3556dff0d730a133c505e3ec34f4ec63d`（2026-12-15），GPL-3.0。  
   `vendor/upstream-src/` 为该源码树的 A7R3A 移植分支，包含菜单、触摸、相册/实时取景示波器、对焦、校色、视频和配置等模块。
2. **A7R3A 移植上游**：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)  
   **V1.80**（标签 `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12），GPL-3.0。  
   本版沿用其 ILCE-7RM3A 偏移表、RAM 注入链路、驱动自动化，以及 LUT/WiFi/B门/STAPLE/实时浮窗等 R3A 侧基础。

旧版 V1.80 文件中的 MIT 声明保存在 [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)；完整来源与第三方素材说明见 [NOTICE.md](NOTICE.md)。本项目为独立第三方修改，与 Sony 及上述两个上游项目均无从属或背书关系。

---

## 一、这版包含什么

菜单为 **MENU → 第 7 个大类**，按上游 v3.2 提供 **4 个主页 + 7 个原生二级菜单**，并配套新的 R3A FL4 内核模块。

| 页 | 项目 | 状态/说明 |
|---|---|---|
| **第 1 页** | 水平仪 + 直方图同显 | 双显载荷不随包分发；注入器从本机只读获取并在本地生成，无法生成时该行置灰 |
| | 实时取景画幅遮罩（4:3 / 1:1 / 2.35:1）及显示样式 | 真实模块，R3A 网格偏移已逐槽校验 |
| | 相册显示增强（对焦位置 + 回放示波器 5 档） | 对焦框 + 新示波器 |
| | 菜单触摸控制 / 手势 | 触摸、Fn 2×6 点选、滑动翻页、右下角返回、A5 上半屏滑动后拨轮 |
| | 曝光补偿波轮 | 屏蔽物理波轮；**长按按键调 EV 可独立使用，不要求先屏蔽物理拨盘** |
| **第 2 页** | 原生 4:3 画幅 | 新内核 ABI；R3A 用户态 + SA aspect/BaseCrop/BackupRead 内核虚拟化 |
| | B门 14-bit RAW | 含 14-bit BULB 内核补丁 |
| | 5GHz WiFi（关闭/自动/36/44/149/161） | 旧版六档信道切换；上游新 SDIO 聚合/高清图传未移植 |
| | 扩展长曝档位 | 新 FL4 LEXP 命令；使用注意见下 |
| | UI 60fps 加速 / 机背屏 60fps 取景 | 含旧版 UI 60fps 与上游机背屏 60fps |
| **第 3 页** | 自定义 LUT 设置 | 上游 v3.2 新用户态：新影调模式、PP 叠加、实时 LUT 浮窗；支持 ZVLOOK01（`.bin`）与 ZPLOOK01（`.zplook/.zpl`） |
| | 快门音效设置 | ADF 自定义音效路径；R3A 原厂音挂起/恢复槽位未解析，已禁用原厂音挂起 |
| | 包围对焦设置 | 上游 v3.2 模块 + R3A 运行时解析 |
| | 视频增强设置 | 内核视频钩子分组；H.265/HEVC、GOP、NR、DCV 等；实测支持 4K30/25p、1080p60/50p |
| | 机背屏幕校色 | VPH 3×3 CCM，仅机背 LCD |
| | STAPLE 追踪增强 | 新版内核模块与用户态 |
| **第 4 页** | 实时取景示波器（5 档） | RGB/亮度/矢量/波形/伪色；含浮窗重绘、黑像素/残留与性能修复 |
| | 自动保存设置到卡 / 立即保存全部设置 | `A7R3EXT\CONFIG.CFG`；正式版恢复配置加载与保存 |
| | 恢复全部默认设置 | 上游行为；会关闭多数增强项，需按需重新开启 |

**最终构建实机验证**（ILCE-7RM3A fw 1.00）确认了：触摸、H.265 视频组
（4K30/25p、1080p60/50p）、原生 4:3、实时取景遮罩、扩展长曝、LUT 设置与新
LUT 影调、相册/实时取景示波器及浮窗性能/残留/伪色、长按按键调 EV，以及正式版
启动时加载既有 `CONFIG.CFG`。详细移植记录与偏移依据见 [docs/PORT-V200.md](docs/PORT-V200.md)。

### 已知限制与使用注意

- **曝光补偿长按**：选择“长按按键调曝光补偿”后，长按所选按键并转动前后波轮或正面转盘即可调 EV，**无需先打开“屏蔽物理曝光波轮”**；“屏蔽物理曝光波轮”仍可独立开启。
- **扩展长曝**：相机需关闭静音拍摄/电子前帘静音拍摄，并设为单张驱动模式；否则可能表现为原生 BULB 行为。
- **双显**：运行时载荷由注入器在本机从相机的 `viewStlrec.uxc`（或用户自备副本）只读生成，**不入库、不随发布包分发**；生成失败时“水平仪 + 直方图同显”保持置灰。
- **快门音效**：R3A 上 6 个 `ObjSystemSound` 挂起/恢复槽位未解析并已强制置 0，因此不会挂起原厂快门音；自定义 ADF 音效仍可用。
- **5GHz WiFi**：仅旧版六档信道切换；上游 v3.2 的 SDIO 聚合/高清图传增强未移植。
- **LUT**：菜单插件初始化时会自动扫描所有已挂载 SD 卡，并把发现的全部包列进 **“切换 LUT 包”**。在 LUT 设置页点 **“刷新 SD 卡 LUT 包”** 仍可重新扫描。菜单按所选单包生效（上游 v3.2 的逐包切换，不是 V1.80 的“全部”合并目录）；扫描时还会额外读取 `/tmp_bt` 下的 RAM 包。
- **升级旧配置**：旧版 `CONFIG.CFG` 可能保存了关闭状态；如果触摸/双显等看起来没生效，删除 SD 卡上的 `A7R3EXT\CONFIG.CFG` 或执行“恢复全部默认设置”后重新开启。
- **手机注入器**：本版仍以 Windows 一键注入为正式支持路线；新的手机 OTG 注入器正在测试，尚未随本菜单仓库发布。
- 仅适配 **ILCE-7RM3A fw 1.00**；不要刷写、不要替换为 A7R3 的偏移/内核模块。

> 相机 dmesg 中偶见的 `Unhandled prefetch abort: breakpoint debug exception ...` 是原厂启动过程本身就存在的日志；历史各版本日志中都能看到，与本项目注入无关。

---

## 二、使用方法

### 准备

| 项 | 要求 |
|---|---|
| 相机 | ILCE-7RM3A，电量 50% 以上或假电池供电 |
| 电脑 | Windows 10/11 64 位，PowerShell 5.1+ |
| USB | 数据线直连电脑，不要经过 Hub；相机 USB 连接设为“大容量存储” |
| Python | 3.8+ 64 位；依赖在 `.toolchain\` 中，注入脚本会自动使用 |
| 权限 | 首次绑定驱动需要管理员权限（一键脚本会请求 UAC） |

### 一键注入

1. 双击 **`一键注入.cmd`**。
2. 脚本会自动绑定 libusb-win32 驱动、加载 `prebuilt\a7r3_fl4_r3a.ko`、注入
   `dist\addon_lut.so`，结束后恢复 Windows 原生驱动。
3. 首次使用若驱动证书未登记，按提示用随包 `host\win_driver\zadig-2.8.exe` 手动绑定一次。
4. 成功后按相机 MENU，第 7 个大类即拓展菜单。

卸载：双击 **`卸载.cmd`**（或 `.\test.ps1 -Quit`）。彻底恢复：拔电池 10 秒。
同一开机周期不要重复注入。

### 常用操作

- **LUT**：把 `.bin` / `.zplook` / `.zpl` 包放到 SD 卡根目录 `LUT\`（兼容旧名 `ZVC\`）；随仓库的 `lut\` 含 6 个 ZVLOOK01 包（GPL-3.0），可拷入 SD 卡。V2.03 起插件初始化时会自动扫描这些包；换卡或补包后可在 LUT 设置页点“刷新 SD 卡 LUT 包”，再选包和 look。`.zplook` 的相对矩阵会由内核乘上当前原厂矩阵；示例 .zplook 可参考 [docs/ZPLOOK.md](docs/ZPLOOK.md)。
- **保存设置**：第 4 页“立即保存全部设置”或自动保存，写入 `A7R3EXT\CONFIG.CFG`。
- **EV**：进入“曝光补偿波轮”子菜单，直接选择“长按按键调曝光补偿”指定按键即可；物理拨盘屏蔽是另一个独立开关。
- **示波器**：第 4 页选择模式；相册/实时取景浮窗支持小窗/双击放大、点击切换模式。

---

## 三、构建（开发者）

```powershell
# 依赖：Python 3.8+、Zig（set ZIG_EXE、放入 .toolchain\ 或 pip install ziglang）
python -m ziglang version

# 1) 菜单模块（vendor -> build/src -> build/addon_lut.so）
.\build.ps1

# 2) FL4 内核模块（Zig 版，无需 ARM GCC）
.\kmod\fl4\build_zig.ps1 -Out .\prebuilt\a7r3_fl4_r3a.ko
```

`build.ps1` 会先运行 `tools/rebase_latest.py` 与 `tools/port_patches_latest.py`，
覆盖 `local/`、同步本地 `fl4_abi.h`、用 Zig 编译 freestanding ARM `.so`，最后
执行 `so_doctor.py` 和 `undef_check.py`。没有相机 sysroot 固件库时会按
freestanding 方式链接，要求强未定义符号为 0；`sysroot/README.md` 说明了
可选链接环境。

字模（仅在修改中文文案时需要）由 OFL-1.1 的 Source Han Sans SC 生成：

```powershell
python tools\gen_lut_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_dcal_font.py   --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
```

### V2.03 产物

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 1,282,000 B | `60f8d55671974da9d90ba2776b3530a464162b6dbd3d54752e0f946c81d3268f` |
| `dist/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 45,128 B | `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888` |

`dist/SHA256SUMS.txt` 记录了 `dist/` 中正式文件的完整校验值。构建要求：
`addon_lut.so` 强未定义符号 0（弱引用 3 个允许可空）；内核模块为 ARM ET_REL，
`e_flags=0x05000200`。

---

## 四、历史、许可与来源

- V1.80 及更早的更新记录：[VERSION.txt](VERSION.txt)、[docs/CHANGELOG.md](docs/CHANGELOG.md)；
  V2.00 的移植过程与设计记录：[docs/PORT-V200.md](docs/PORT-V200.md)。
- **两个上游项目**的链接、版本与许可：见本页开头和 [NOTICE.md](NOTICE.md)。
- 整体许可 **GPL-3.0-only**；组件清单、旧 MIT 声明、字体 OFL 与第三方 LUT 说明：
  [LICENSE.md](LICENSE.md)、[licenses/](licenses/)。
- 随包 `lut/*.bin` 来自 YN-error/a7r3-toolkit ← dino2048/ZV-E10-Custom-LUT，GPL-3.0；
  来源与正确性说明见 [lut/NOTICE.md](lut/NOTICE.md)、[docs/LUT-PACKS.md](docs/LUT-PACKS.md)。
- 没有分发 Sony 固件、固件库或双显运行时载荷；一切补丁只写入 RAM，不写 Flash。
