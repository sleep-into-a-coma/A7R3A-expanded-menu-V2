# A7R3A 拓展菜单 V2.10（上游 v3.3 移植版）

> **⚠️ 当前 main 的 v3.4 移植为 WIP，非正式发布版。** 上游 v3.4 的 WB 增强 /
> PTP RAW 等正在移植：WB 核心已测通但 LPF 阻尼尚未实现；PTP RAW 相机端已加载
> (`armed=1`)、手机 1.3.1 已能连接并读到槽信息；手机 2.0.0 已重构为可折叠侧栏 + 底部四页
> （注入/监视/传输/设置），支持从本仓库 `update/manifest.json` 更新 addon/FL4/DMA、
> 可选 RAM LUT 与相机 SD 的 LUT/WAV 写入，以及原最新 RAW 帧预览与删除弹窗修复
> （离线验证通过，真机 UI/更新/资源/拉帧仍待复测）；LIRO 暂停。
> **原生 4:3 + JPEG 单独拍摄修复（issue #1）**：当前 `dist/addon_lut.so` 已实际编入上游
> v3.4 `e6e04c8` 的 CanvasSizeAcsr/MprCtrlStillMgr 缓存重建与关闭 4:3 时回退 3:2 逻辑；
> 旧的 A7R3A `local/modules/a7r3_aspect43.c` 覆盖已移除，R3A 偏移纳入 `tools/carry_map.json`。
> **`USB RAW直出` 不再置灰**：可在 `libptp.so`/`libInfraUsbCmn.so` 未加载时先开启
> （`SDK_PTP_RAW=ON_PENDING_LIBS`），切到 PC Remote 加载两库后自动完成 DMA/hooks 激活。
> 未完成项和候选产物哈希见 [docs/PORT-V34-WIP.md](docs/PORT-V34-WIP.md)。
> 下列 V2.10 内容属于稳定基线，不代表本分支全部已验证。

> 适用机型：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`。  
> 其它机型偏移不同，注入器会拒绝注入。  
> **纯 RAM 注入 · 不写 Flash · 不改固件文件 · 拔电池即完全恢复。**

独立开源仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：**GPL-3.0-only**（见 [LICENSE](LICENSE)、[LICENSE.md](LICENSE.md)、[NOTICE.md](NOTICE.md)）。

> **V2.10（2026-12-24，上游 v3.3 移植版）**：核心菜单与功能上游升级到 v3.3
> （commit `8edba593eebd1e2dd37880c0605f53574af8b410`）。合入机内 JPEG 双重曝光、
> 圆盘快捷菜单、包围对焦侧栏等相机端功能；A7R3A 上禁用通用浮窗的 VDF pre-flip
> 路径以修复进出菜单整机卡顿，并让波形浮窗在菜单关闭后延迟 400ms 重建底图，
> 修复呼出轮盘时的旧菜单残留。圆盘菜单快捷键新增“长按多选择器中央”。
> 详细移植、验证范围与已知限制见 [docs/PORT-V33.md](docs/PORT-V33.md)。

> **固化 / Flash 风险声明**：本版**不导入、不编译、不打包、不运行**上游 v3.3 的
> persistent-entry / Flash 安装路线。该上游路线会写 `/etc/A7R3PRE.SO` 与
> `/etc/ld.so.preload`，并清零 `/dev/nflasha5` 前 64 字节以关闭 WBI 休眠快照；它面向
> A7R3 v3.10，**A7R3A 未经验证，写坏启动链可能导致相机无法开机或变砖**。请只使用
> 纯 RAM 注入，不要自行执行上游固化/写 Flash 流程。

## 两个上游项目

本独立版建立在以下两个上游项目之上，特此明确署名：

1. **核心菜单与功能上游**：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)  
   `v3.3`，commit `8edba593eebd1e2dd37880c0605f53574af8b410`（2026-12-23），GPL-3.0。\
   `vendor/upstream-src/` 为该源码树的 A7R3A 移植分支，包含菜单、触摸、相册/实时取景示波器、对焦、校色、视频、双曝光、圆盘菜单等模块；本版只移植相机端功能，未导入上游桌面端和固化/Flash 安装器。
2. **A7R3A 移植上游**：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)  
   **V1.80**（标签 `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12），GPL-3.0。  
   本版沿用其 ILCE-7RM3A 偏移表、RAM 注入链路、驱动自动化，以及 LUT/WiFi/B门/STAPLE/实时浮窗等 R3A 侧基础。

旧版 V1.80 文件中的 MIT 声明保存在 [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)；完整来源与第三方素材说明见 [NOTICE.md](NOTICE.md)。本项目为独立第三方修改，与 Sony 及上述两个上游项目均无从属或背书关系。

---

## 一、这版包含什么

菜单为 **MENU → 第 7 个大类**，按上游 v3.3 提供 4 个主页与原生二级菜单，并配套 R3A FL4 内核模块。下表保留 V2.00 已验证功能并补充 V2.10 项；V2.10 本轮实机范围见下文。

| 页 | 项目 | 状态/说明 |
|---|---|---|
| **第 1 页** | 水平仪 + 直方图同显 | V1 双显载荷不随包分发；注入器从本机只读获取并在本地生成，无法生成时该行置灰；v3.3 的 V2 载荷未移植 |
| | 实时取景画幅遮罩（4:3 / 1:1 / 2.35:1）及显示样式 | 真实模块，R3A 网格偏移已逐槽校验 |
| | 相册显示增强（对焦位置 + 回放示波器 5 档） | 对焦框 + 新示波器 |
| | 菜单触摸控制 / 手势 | 触摸、Fn 2×6 点选、滑动翻页、右下角返回、A5 上半屏滑动后拨轮 |
| | 曝光补偿波轮 | 屏蔽物理波轮；**长按按键调 EV 可独立使用，不要求先屏蔽物理拨盘** |
| **第 2 页** | 原生 4:3 画幅 | 新内核 ABI；R3A 用户态 + SA aspect/BaseCrop/BackupRead 内核虚拟化 |
| | B门 14-bit RAW | 含 14-bit BULB 内核补丁 |
| | 5GHz WiFi（关闭/自动/36/44/149/161） | 旧版六档信道切换；上游新 SDIO 聚合/高清图传未移植 |
| | 扩展长曝档位 | 新 FL4 LEXP 命令；使用注意见下 |
| | UI 60fps 加速 / 机背屏 60fps 取景 | 含旧版 UI 60fps 与上游机背屏 60fps |
| **第 3 页** | 自定义 LUT 设置 | 上游 v3.3 用户态：新影调模式、PP 叠加、实时 LUT 浮窗；支持 ZVLOOK01（`.bin`）与 ZPLOOK01（`.zplook/.zpl`） |
| | 快门音效设置 | ADF 自定义音效路径；R3A 原厂音挂起/恢复槽位未解析，已禁用原厂音挂起 |
| | 包围对焦设置 | 上游 v3.3 模块 + 包围对焦侧栏视图 + R3A 运行时解析 |
| | 视频增强设置 | 内核视频钩子分组；H.265/HEVC、GOP、NR、DCV 等；实测支持 4K30/25p、1080p60/50p |
| | 机背屏幕校色 | VPH 3×3 CCM，仅机背 LCD |
| | STAPLE 追踪增强 | 新版内核模块与用户态 |
| **第 4 页** | 实时取景示波器（5 档） | v3.3 V2 全分辨率输入；A7R3A 上通用浮窗改用 present-hook 兼容路径（见限制） |
| | 圆盘快捷菜单（快捷键含“长按多选择器中央”） | 176×176 快捷轮盘；长按呼出，松开中央后推摇杆选择，松开摇杆执行；Fn/MENU/C1~C4 原逻辑未改 |
| | 机内 JPEG 双重曝光（子菜单） | 上游 v3.3 新功能：开关/混合/叠影/画质/隐藏键/浏览器；已编入，本轮未逐项实测 |
| | 自动保存设置到卡 / 立即保存全部设置 | `A7R3EXT\CONFIG.CFG`；正式版恢复配置加载与保存 |
| | 恢复全部默认设置 | 上游行为；会关闭多数增强项，需按需重新开启 |

**V2.10 本轮实机验证**（ILCE-7RM3A fw 1.00）确认了：扩展菜单进入/切换与触摸选项；
圆盘快捷菜单“长按多选择器中央”呼出、松开中央后推摇杆选择并松开执行；Fn 模式原有
快捷键逻辑实测正常（MENU/C1~C4 走同一未改动路径，本轮未逐项复测）；实时取景示波器/
波形浮窗在菜单进出时不再卡顿，退出设置菜单后立刻呼出轮盘不再出现旧菜单残留。
启动日志确认 v3.3 各模块初始化、LUT 包扫描、双显 V1 载荷与 VDF 钩子挂载。其余 v3.3
新增功能（双重曝光拍摄流程、包围对焦侧栏、音频电平条避让、AI bridge、DISP/双显 V2
等）已编入并启动初始化，但本轮未逐项实机验证，详见 [docs/PORT-V33.md](docs/PORT-V33.md)。
V2.00 历史验收记录见 [docs/PORT-V200.md](docs/PORT-V200.md)。

### 已知限制与使用注意

- **曝光补偿长按**：选择“长按按键调曝光补偿”后，长按所选按键并转动前后波轮或正面转盘即可调 EV，**无需先打开“屏蔽物理曝光波轮”**；“屏蔽物理曝光波轮”仍可独立开启。
- **扩展长曝**：相机需关闭静音拍摄/电子前帘静音拍摄，并设为单张驱动模式；否则可能表现为原生 BULB 行为。
- **双显 / DISP**：注入器仍只生成并注入 V1 双显载荷（从相机的 `viewStlrec.uxc` 或用户自备副本只读生成，**不入库、不随发布包分发**，生成失败时该行置灰）；上游 v3.3 的 V2 双显载荷与 DISP 直方图移位未适配 A7R3A。`disp_state` 的直方图位置重试在 4 次匹配失败后停止并记录 `SDK_HIST_NO_MATCH`，该移位增强不可用。
- **快门音效**：R3A 上 6 个 `ObjSystemSound` 挂起/恢复槽位未解析并已强制置 0，因此不会挂起原厂快门音；自定义 ADF 音效仍可用。
- **5GHz WiFi**：仅旧版六档信道切换；上游 v3.3 的 SDIO 聚合/高清图传增强未移植。
- **LUT**：菜单插件初始化时会自动扫描所有已挂载 SD 卡，并把发现的全部包列进 **“切换 LUT 包”**。在 LUT 设置页点 **“刷新 SD 卡 LUT 包”** 仍可重新扫描。菜单按所选单包生效（上游 v3.3 的逐包切换，不是 V1.80 的“全部”合并目录）；扫描时还会额外读取 `/tmp_bt` 下的 RAM 包。
- **v3.3 通用浮窗兼容**：A7R3A 上通用浮窗（实时波形/示波器）使用 V2.03 的 present-hook 三面绘制路径；VDF pre-flip 只保留给 ghost/panel/toast。因此 v3.3 的 VDF 1:1 浮窗同步在此分支被有意旁路。原生菜单/侧栏退出后波形浮窗延迟 400ms 重建底图，以避免旧菜单画面残留在浮窗底图中。
- **圆盘菜单“长按多选择器中央”**：5 向摇杆按住中央时不能同时上报方向。该模式下长按呼出后须松开中央，再推摇杆选择；松开摇杆执行（未选方向时短按中央关闭）。Fn/MENU/C1~C4 仍是按住、选择、松开执行；按住中央时用控制轮选择并松开中央，仍按原逻辑执行。
- **触摸追踪 / ttrack**：上游 v3.3 的 `a7r3_ttrack` 内核模块、touch-track 用户态与实验性 probe 不参与本版构建，本版不提供触摸追踪增强。
- **固化 / Flash**：本版不包含上游 persistent-entry/Flash 安装器，不支持固化；详见本页顶部风险声明。
- **升级旧配置**：旧版 `CONFIG.CFG` 可能保存了关闭状态；如果触摸/双显等看起来没生效，删除 SD 卡上的 `A7R3EXT\CONFIG.CFG` 或执行“恢复全部默认设置”后重新开启。
- **手机注入器**：配套 Android 端已更新为 **A7R3A Injector Mobile** v1.2.1（包名 `com.a7r3a.otg`，APK `A7R3A-Injector-Mobile-1.2.1.apk`），内置带 `872fa75` LUT 选择器修复的 V2.10 `addon_lut.so`（SHA-256 `bb20713737e405889226ba123e6afe384b5d3d1ba94ffc42440cd48fe950f2be`）、FL4 内核模块与 loader；Windows 一键注入仍是本仓库的桌面路线。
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
python tools\gen_radial_menu_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_fb_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
```

### V2.10 产物

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 1,864,996 B | `fa48f32c95f0c178217257794f0f19d61a2d321f28389e32b20babc9c43e2364` |
| `dist/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 45,128 B | `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888` |

`dist/SHA256SUMS.txt` 记录了 `dist/` 中正式文件的完整校验值。构建要求：
`addon_lut.so` 强未定义符号 0（弱引用 3 个允许可空）；内核模块为 ARM ET_REL，
`e_flags=0x05000200`。

配套手机端 **A7R3A Injector Mobile v1.2.1** APK（`A7R3A-Injector-Mobile-1.2.1.apk`，
1,009,187 B，SHA-256 `085c65dda80415af0a26ae0dba8f9d4e5566c206bff29a660f60c1fb2218fbcf`）
内置带 `872fa75` LUT 选择器修复的 V2.10 `addon_lut.so`
（1,865,200 B，SHA-256 `bb20713737e405889226ba123e6afe384b5d3d1ba94ffc42440cd48fe950f2be`）、
FL4 内核模块与 loader；不是 V2.10 发布时的原始 `dist/addon_lut.so`。

### Android 注入包更新（Git 下发）

手机端 **A7R3A Injector 2.0.0** 可从本仓库读取
[`update/manifest.json`](update/manifest.json)，只更新 `dist/addon_lut.so`、
`dist/a7r3_fl4_r3a.ko` 与 `prebuilt/a7r3_dma.ko`，无需为菜单更新重发 APK。
加载器 `a7r3_ramload` 不在此 manifest 中，始终由 APK 内置。

payload 更新后刷新清单并推送即可：

```powershell
python tools\update_manifest.py --update-id 20261230-abcdef0
python tools\update_manifest.py --check
git add update/manifest.json
git commit -m "update: publish menu payload 20261230-abcdef0"
git push origin main
```

协议、固定下载源、大小/SHA-256/ELF 校验和信任边界见
[`update/README.md`](update/README.md)。

---

## 四、历史、许可与来源

- V1.80 及更早的更新记录：[VERSION.txt](VERSION.txt)、[docs/CHANGELOG.md](docs/CHANGELOG.md)；
  V2.10（上游 v3.3 移植）的移植与验证记录：[docs/PORT-V33.md](docs/PORT-V33.md)；
  V2.00 的移植过程与设计记录：[docs/PORT-V200.md](docs/PORT-V200.md)。
- **两个上游项目**的链接、版本与许可：见本页开头和 [NOTICE.md](NOTICE.md)。
- 整体许可 **GPL-3.0-only**；组件清单、旧 MIT 声明、字体 OFL 与第三方 LUT 说明：
  [LICENSE.md](LICENSE.md)、[licenses/](licenses/)。
- 随包 `lut/*.bin` 来自 YN-error/a7r3-toolkit ← dino2048/ZV-E10-Custom-LUT，GPL-3.0；
  来源与正确性说明见 [lut/NOTICE.md](lut/NOTICE.md)、[docs/LUT-PACKS.md](docs/LUT-PACKS.md)。
- 没有分发 Sony 固件、固件库或双显运行时载荷；没有导入上游固化/Flash 安装器。所有补丁只写入 RAM，不写 Flash。
