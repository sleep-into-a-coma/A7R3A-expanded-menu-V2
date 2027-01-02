# A7R3A 拓展菜单 V2.25

仅适用于 **Sony ILCE-7RM3A，固件 1.00，build `37161_01.2021032401`**。请勿用于 ILCE-7RM3 或其他机型。

**[下载 V2.25](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.25)** · [发布说明](docs/V2.25-RELEASE.md) · [功能矩阵](docs/FEATURE-MATRIX.md) · [功能来源与二次开发指南](docs/FEATURE-ORIGINS.md)

本仓库独立维护 A7R3A 拓展菜单，按机型需求选择移植、修改或独立开发功能。指南逐项列出原始来源、A7R3A 改动和本项目独立实现的部分。

**开发中** · [V2.26-dev 光学景深 HUD 与五页菜单](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/dev/v226-dof/docs/PORT-V226.md) 已完成离线验证，待真机测试。正式版仍为 V2.25。

## 从 V2.24 升级

- **机背屏幕校色**改用新版校色模板。修复了移植测试版中部分模板未加载时整个菜单置灰的问题。开机后会重试并恢复原有校色设置。
- 新增对焦区域限制及配置保存，优化快捷菜单与波形显示，加入 AED 模型扫描、AED 加速和 USB Remote Transfer。
- 更新 14-bit B 门、4:3 与 LA-EA5 增强，保留 A7R3A 的 RAW 处理旁路、插灯曝光模拟和白平衡增强。

## 下载与安装

- **Windows** 下载 `A7R3A-ExpandedMenu-V2.25.zip`，完整解压后运行 `一键注入.cmd`。请配套更新插件和 FL4。
- **Android** 下载 `A7R3A-Injector-Mobile-2.0.4.apk`（versionCode 21）。已装 2.0.0 及以上版本也可在设置中检查菜单更新。
- **已有固化加载器** 的相机请按指南更新 SD 槽。自动加载菜单后请勿再次注入。
- **高风险可选固化** 单独提供 `A7R3A-Persist-V2.25-Optional.zip`，仅限 PC。它会写相机内部 Flash，操作失败或断电可能导致相机无法开机。使用前请读 `A7R3A-Persist-Guide.md`。主包和 APK 默认只做 RAM 注入。

## 选装 SD 卡资源

从主包 `sd_card/A7R3EXT/` 将需要的文件合并到 SD 卡根目录的 `A7R3EXT/`。保留原有配置和 `PERSIST` 文件夹，覆盖同名文件前请备份。手机菜单更新和可选固化安装器不会自动复制这些资源。

| 功能 | 相对 A7R3EXT 的文件路径 |
|---|---|
| 鸟类识别 | `MODELS/bird_c2c.bin`、`MODELS/bird_c3b.bin`，复制后在菜单中扫描 SD 卡模型 |
| AED 加速 | `AED_BST.KO` |
| LA-EA5 增强 | `LAEA5_AF.KO`，A、B 两槽共用 |

## 验证范围

机主已在 ILCE-7RM3A 上确认 A 槽 seq=17 的 V2.25-dev2 机背校色测试通过。正式版移除了开发版本后缀，重新构建两次结果一致。校色模拟测试和可选固化包 90 项离线测试通过。Android 2.0.4 沿用上版调试签名，已核验签名和内置文件。

正式版未重新上机，手机安装、完整固化安装流程、USB 实际传输、鸟类模型、加速和转接环等仍需逐项实测。请用随附的 SHA256SUMS 文件核验下载内容。手机更新编号为 `20270102-v225-c2946acf`。

[本版移植与实测记录](docs/UPSTREAM-V373-PORT.md) · [V2.24 RAW 实拍记录](docs/UPSTREAM-V362-PORT.md)
以下历史测试结果仅适用于相应版本。

> 适用机型：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`。  
> 其它机型偏移不同，注入器会拒绝注入。  
> **默认流程：纯 RAM 注入 · 不写 Flash · 不改固件文件 · 拔电池即完全恢复。**
> 可选固化包是独立的例外，风险见上。

独立开源仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：**GPL-3.0-only**（见 [LICENSE](LICENSE)、[LICENSE.md](LICENSE.md)、[NOTICE.md](NOTICE.md)）。

> **V2.10 历史版本（2026-12-24，上游 v3.3 移植版）**：核心菜单与功能来源升级到 v3.3
> （commit `8edba593eebd1e2dd37880c0605f53574af8b410`）。合入机内 JPEG 双重曝光、
> 圆盘快捷菜单、包围对焦侧栏等相机端功能；A7R3A 上禁用通用浮窗的 VDF pre-flip
> 路径以修复进出菜单整机卡顿，并让波形浮窗在菜单关闭后延迟 400ms 重建底图，
> 修复呼出轮盘时的旧菜单残留。圆盘菜单快捷键新增“长按多选择器中央”。
> 详细移植、验证范围与已知限制见 [docs/PORT-V33.md](docs/PORT-V33.md)。

> **可选固化 / Flash 风险声明**：默认一键注入与手机 APK 只做纯 RAM 注入。另附的 PC
> 可选固化包会写相机内部 Flash：`/etc/A7R3PRE.SO` 与 `/etc/ld.so.preload`；干净相机还
> 可能需要经另行明确授权，用官方接口失效 `/dev/nflasha5` 的 WBI 休眠快照。**错误、兼容性
> 失败、固件不匹配或写入中断电可能导致相机无法开机/变砖，严重时需服务模式或维修。**
> 该固化方案在 2026-12-28 用 `d89bde13…`、2026-12-29 用 V2.21 的 `97c1bb31…`/`6b6c7564…`
> 先后真机冷启动成功；2026-12-30 的 V2.22fix 最终 clean addon `5675fd9c…` + FL4 +
> ABI 2 loader 也从 A 槽 `seq=9` 完成真冷启动。固化的高风险性质不变；不能接受风险者请
> 只用默认纯 RAM 注入。

## 主要移植来源与历史参考

A7R3 是核心菜单与多项功能的主要移植来源。早期 A7R3A 项目提供了移植和手机注入流程参考，相关代码与素材继续保留署名。

1. **核心菜单与功能来源** [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)\
   `v3.7.3`（tag `v3.7.3`，commit `64c4ecb66e65d3f8e01a5141470b4c7f6e703256`），GPL-3.0。\
   `vendor/upstream-src/` 为该源码树的 A7R3A 移植分支，包含菜单、触摸、相册/实时取景示波器、对焦、校色、视频、双曝光、圆盘菜单，以及 v3.4 新增的白平衡增强（WB_EXT）与 USB 3.0 PTP RAW 直出模块；默认主包只移植相机端 RAM 功能，未导入上游桌面端和固化安装器。可选固化包作为单独的高风险附件分发。
2. **A7R3A 早期移植参考**：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
   **V1.80**（标签 `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12），GPL-3.0。  
   早期版本参考其 ILCE-7RM3A 适配、RAM 注入链路与手机注入流程。沿用的偏移表、驱动管理及 LUT/WiFi/B 门/STAPLE/实时浮窗等代码保留原始声明。

旧版 V1.80 文件中的 MIT 声明保存在 [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)；完整来源与第三方素材说明见 [NOTICE.md](NOTICE.md)。本项目为独立第三方修改，与 Sony 及上述项目均无从属或背书关系。

---

## 一、这版包含什么

菜单为 **MENU → 第 7 个大类**。V2.20 在 V2.10（上游 v3.3）基线上合入上游 v3.4 的
WB_EXT 与 PTP RAW，保留 v3.3 的 4 个主页与原生二级菜单，并配套 R3A FL4 内核模块；
V2.21 在其上修复启动健康门竞态与 aspect43 启动崩溃，并完成 LPF 阻尼。

### V2.22fix 上游 v3.4 增量与验证状态

| 项目 | 状态/说明 |
|---|---|
| 白平衡增强（WB_EXT + LPF 阻尼） | ✅ WB 核心（`SDK_WB_READY=1`）与 LPF 阻尼（FAST/SLOW/VERY_SLOW/FREEZE）已由用户真机复测通过；日志不记录具体档位视觉效果 |
| USB RAW 直出（PTP RAW） | ✅ 相机端注入链路已验证：`READY/ON`、`BURST15_OK`、`HOOK_OK`，DMA `armed=1`；⚠ 手机/PC 实际拉帧与预览仍未宣称验收 |
| USB RAW 延迟激活 | 📦 PTP 库未加载时也可先开启，切到 PC Remote 后自动完成 DMA/hooks 激活；2026-12-29 日志到达 `HOOK_OK`，完整交互按具体场景验收 |
| 原生 4:3 + JPEG 单独拍摄修复（issue #1） | 📦 源码与二进制校验通过；V2.22fix 将启动恢复改为延迟重建、把菜单交互后的运行时切换保留为即时重建；4:3 运行时切换与 JPEG 单独拍摄仍应另行真机复测 |
| LIRO “插灯曝光模拟” | ✅ R3A converter table 与 mode 8 已编入（`A7R3_FEAT_LIRO=1`）；2026-12-30 真机开启/关闭正常，关闭恢复日志命中 `DEFER → WAIT_MENU → SETTLE → TRY=1 → DONE=1`；开启态空闲时仍会让相机把外闪视为未接入 |
| STAPLE 追踪增强 | ✅ 已就绪（`SDK_STAPLE_READY=0x10000`、`SDK_STAPLE_SET=0x1`）；V2.22fix 对 FL4 写锁竞争导致的 `-EBUSY` 保留上次验证状态，不再误置灰 |

> 下表保留 V2.00/V2.10 的功能基线，不代表每个 v3.4 增量都已完成实机验收；
> V2.22fix 的变更与验证边界见 [docs/V2.22fix-RELEASE.md](docs/V2.22fix-RELEASE.md) 和
> [docs/PORT-V34-WIP.md](docs/PORT-V34-WIP.md)。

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

- **WB 增强**：白平衡核心已测通；LPF 阻尼档位自 V2.21 FL4 起实现（FAST/SLOW/VERY_SLOW/FREEZE），用户已真机复测通过。日志只能证明加载与接口状态，不能证明各档位视觉差异。
- **USB RAW 直出**：相机端注入与 hook 已加载，`BURST15_OK`、`HOOK_OK`、DMA `armed=1`；实际拍照后拉帧、实时监看和手机预览尚未成功验证，PC GUI/CLI 也没有成功传输记录。
- **原生 4:3 + JPEG 单独拍摄**：当前 addon 已编入上游 `e6e04c8` 的 CanvasSizeAcsr/MprCtrlStillMgr 缓存重建和关闭 4:3 时回退 3:2；V2.22fix 将启动配置恢复改为延迟重建、把正常启动后菜单内的运行时切换保留为即时重建。4:3 运行时切换与 JPEG 单独拍摄仍应另行真机复测。
- **插灯曝光模拟**：开启后空闲时会主动向 Liro 发送“未接灯”以恢复曝光模拟，这是原 LIRO 方案的固有副作用，相机可能暂时把外闪视为未接入；关闭后退出设置菜单并回到实时取景，V2.22fix 会延迟发送原厂 `mounted` 恢复命令。不要在设置菜单内等待它立即恢复闪光灯状态。
- **曝光补偿长按**：选择“长按按键调曝光补偿”后，长按所选按键并转动前后波轮或正面转盘即可调 EV，**无需先打开“屏蔽物理曝光波轮”**；“屏蔽物理曝光波轮”仍可独立开启。
- **扩展长曝**：相机需关闭静音拍摄/电子前帘静音拍摄，并设为单张驱动模式；否则可能表现为原生 BULB 行为。
- **双显 / DISP**：注入器仍只生成并注入 V1 双显载荷（从相机的 `viewStlrec.uxc` 或用户自备副本只读生成，**不入库、不随发布包分发**，生成失败时该行置灰）；上游 v3.3 的 V2 双显载荷与 DISP 直方图移位未适配 A7R3A。`disp_state` 的直方图位置重试在 4 次匹配失败后停止并记录 `SDK_HIST_NO_MATCH`，该移位增强不可用。
- **快门音效**：R3A 上 6 个 `ObjSystemSound` 挂起/恢复槽位未解析并已强制置 0，因此不会挂起原厂快门音；自定义 ADF 音效仍可用。
- **5GHz WiFi**：仅旧版六档信道切换；上游 v3.3 的 SDIO 聚合/高清图传增强未移植。
- **LUT**：菜单插件初始化时会自动扫描所有已挂载 SD 卡，并把发现的全部包列进 **“切换 LUT 包”**。在 LUT 设置页点 **“刷新 SD 卡 LUT 包”** 仍可重新扫描。菜单按所选单包生效（上游 v3.3 的逐包切换，不是 V1.80 的“全部”合并目录）；扫描时还会额外读取 `/tmp_bt` 下的 RAM 包。
- **v3.3 通用浮窗兼容**：A7R3A 上通用浮窗（实时波形/示波器）使用 V2.03 的 present-hook 三面绘制路径；VDF pre-flip 只保留给 ghost/panel/toast。因此 v3.3 的 VDF 1:1 浮窗同步在此分支被有意旁路。原生菜单/侧栏退出后波形浮窗延迟 400ms 重建底图，以避免旧菜单画面残留在浮窗底图中。
- **圆盘菜单“长按多选择器中央”**：5 向摇杆按住中央时不能同时上报方向。该模式下长按呼出后须松开中央，再推摇杆选择；松开摇杆执行（未选方向时短按中央关闭）。Fn/MENU/C1~C4 仍是按住、选择、松开执行；按住中央时用控制轮选择并松开中央，仍按原逻辑执行。
- **触摸追踪 / ttrack**：上游 v3.3 的 `a7r3_ttrack` 内核模块、touch-track 用户态与实验性 probe 不参与本版构建，本版不提供触摸追踪增强。
- **固化 / Flash（可选）**：默认流程和手机 APK 仍只做纯 RAM 注入，不写 Flash。PC 可选固化包会写相机内部 Flash，可能导致无法开机/变砖；仅适合能接受风险并会保留备份的用户。历史验证与当前限制见 [docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)。
- **升级旧配置**：旧版 `CONFIG.CFG` 可能保存了关闭状态；如果触摸/双显等看起来没生效，删除 SD 卡上的 `A7R3EXT\CONFIG.CFG` 或执行“恢复全部默认设置”后重新开启。
- **手机注入器**：**A7R3A Injector 2.0.4**（包名 `com.a7r3a.otg`，versionCode 21；APK `A7R3A-Injector-Mobile-2.0.4.apk`，1,010,894 B，SHA-256 `c80102aac4265ee624d9a2fb9839f21342ce6ca7333717e05c870a82e198827b`），内置 V2.25 的 addon `c2946acf…`、FL4 `bde86bf2…`、DMA 与 loader。它使用原调试证书且 versionCode 更高，按设计可覆盖旧版安装；本轮只做了离线构建与校验，未在手机上重新安装测试。Android 2.0.0+ 仍可通过 Git `update/manifest.json` 取得同一载荷。
- **手机端不支持固化**：手机 APK 仍然只做本次开机的 RAM 注入，不提供写相机 Flash 的固化入口。可选固化包仅在 Windows PC 上运行。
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
   `build\addon_lut.so`（不存在时回退到 `dist\addon_lut.so`），结束后恢复 Windows 原生驱动。
3. 首次使用若驱动证书未登记，按提示用随包 `host\win_driver\zadig-2.8.exe` 手动绑定一次。
4. 成功后按相机 MENU，第 7 个大类即拓展菜单。

卸载：双击 **`卸载.cmd`**（或 `.\test.ps1 -Quit`）。彻底恢复：拔电池 10 秒。
同一开机周期不要重复注入。

### 可选固化（PC only，高风险，默认不安装）

只有明确理解风险并愿意自行承担的用户才使用；普通用户请忽略。该包不是默认一键注入的
替代品，也不会被一键注入或手机 APK 自动调用。

1. 从 [V2.25 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.25)
   单独下载 `A7R3A-Persist-V2.25-Optional.zip`（14,902,838 B，SHA-256
   `d95b21ee3a3b788c233bf92988d8de8f0d058839060195de0fe17c880881e890`），完整解压；
   先读包内 `README.md` 与
   `docs\ONE-CLICK-PERSIST.md`。
2. 双击 **`一键固化.cmd`**。它会申请管理员权限并明确警告：固化会写相机内部 Flash，
   **失败或中途断电可能使相机无法启动/变砖，严重时需服务模式或维修**；只有输入 `AGREE`
   （必要时再输入 `YES`）才会继续。脚本会在首次实际写入前做只读全量 `nflasha10` 备份。
3. V2.25 安装器仅完成离线验证。需要清理或回滚时，请按包内指南使用
   `--uninstall` / `--restore-prev`、SD `DISABLE` 与保留的备份；**不要**在卡在 TRYING
   时盲目删除槽或反复断电。若仍遇到失败，按指南第 6.3 节先完整备份，再把有效新槽写到
   另一槽并严格增加 `seq`，确认有效后配合不带 `--force` 的 `recover`；不要盲目强制清除。

完整风险、逐步操作、冷启动验证、故障恢复与卸载流程见
**[docs/PERSIST-GUIDE.md](docs/PERSIST-GUIDE.md)**；更简洁的摘要见
[docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)。包内还保留了更细的
`docs\ONE-CLICK-PERSIST.md` 与历史实机证据。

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

# 3) LA-EA5 按需加载内核模块（Zig 版）
.\kmod\laea5\build_zig.ps1 -Out .\prebuilt\a7r3_laea5_af_r3a.ko
```

`build.ps1` 会先运行 `tools/rebase_latest.py` 与 `tools/port_patches_latest.py`，
覆盖 `local/`、同步本地 `fl4_abi.h`、用 Zig 编译 freestanding ARM `.so`，最后
执行 `so_doctor.py`、`undef_check.py`、aspect43 回归检查
`tools/check_aspect43_fix.py`、LIRO 回归检查 `tools/check_liro_fix.py` 与 v3.7.3 移植对照
`tools/check_v361_carry.py`。没有相机 sysroot 固件库时会按 freestanding 方式
链接，要求强未定义符号为 0；`sysroot/README.md` 说明了可选链接环境。

字模（仅在修改中文文案时需要）由 OFL-1.1 的 Source Han Sans SC 生成：

```powershell
python tools\gen_lut_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_dcal_font.py   --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_radial_menu_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_fb_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
```

### V2.25 按需加载的模块

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `build/a7r3_laea5_af_r3a.ko` / `prebuilt/a7r3_laea5_af_r3a.ko` | 5,040 B | `542d351da92eb1e98c1d77aa4c836746697c0e23e862070d4300025283aacfe8` |

LA-EA5 内核模块需单独放到卡上 `A7R3EXT\LAEA5_AF.KO`；addon 初始化时不会自动装载它，
只在 LA-EA5 菜单项开启时按需加载。

### V2.25 主包

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 954,452 B | `c2946acfe8c2ca7d3d0eccb4da6ab272c3a1c54fa5ceefccf4b9a17c0ee4aebf` |
| `dist/a7r3_fl4_r3a.ko` | 56,000 B | `bde86bf26faa1139173914c53b4765de27f624d990510ab9159249b92bd07821` |
| `dist/a7r3_dma.ko` / `prebuilt/a7r3_dma.ko` | 10,512 B | `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d` |
| `dist/A7R3_PTP_Raw_GUI.exe` | 32,146,513 B | `d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238` |

`dist/SHA256SUMS.txt` 记录了 `dist/` 中正式文件的完整校验值。构建要求：
`addon_lut.so` 强未定义符号 0（弱引用 5 个允许可空）；内核模块为 ARM ET_REL，
`e_flags=0x05000200`。

V2.25 Release 另附以下重建产物；校验和文件也在同一 Release：

| Release 附件 | 大小 | SHA-256 |
|---|---:|---|
| `A7R3A-Injector-Mobile-2.0.4.apk`（versionCode 21） | 1,010,894 B | `c80102aac4265ee624d9a2fb9839f21342ce6ca7333717e05c870a82e198827b` |
| `A7R3A-Persist-V2.25-Optional.zip`（高风险，默认不安装） | 14,902,838 B | `d95b21ee3a3b788c233bf92988d8de8f0d058839060195de0fe17c880881e890` |
| `A7R3A-ExpandedMenu-V2.25.zip`（源码/发布主包） | 见 Release 校验文件 | 见 Release 校验文件 |

手机 APK 内置 V2.25 addon、新版 FL4 与原 DMA/loader；它沿用原调试证书并提高 versionCode，
按设计可覆盖旧版安装，但本轮未在手机上重新安装测试。手机端 2.0.0 及以上仍可通过 Git
更新 `update/manifest.json` 取得同一载荷，无需重装 APK。

### Android 注入包更新（Git 下发）

手机端 **A7R3A Injector 2.0.0 及以上** 可从本仓库读取
[`update/manifest.json`](update/manifest.json)，只更新 `dist/addon_lut.so`、
`dist/a7r3_fl4_r3a.ko` 与 `prebuilt/a7r3_dma.ko`，无需为菜单更新重发 APK。
加载器 `a7r3_ramload` 不在此 manifest 中，始终由 APK 内置。

提交载荷后，可用以下命令刷新清单并推送。

```powershell
$payload = git rev-parse HEAD
$id = "$(Get-Date -Format yyyyMMdd)-$($payload.Substring(0, 12))"
python tools\update_manifest.py --update-id $id --commit $payload
python tools\update_manifest.py --check --update-id $id --commit $payload
git add update/manifest.json
git commit -m "update: publish menu payload $id"
git push origin main
```

协议、固定下载源、大小/SHA-256/ELF 校验和信任边界见
[`update/README.md`](update/README.md)。

---

## 四、历史、许可与来源

- V1.80 及更早的更新记录：[VERSION.txt](VERSION.txt)、[docs/CHANGELOG.md](docs/CHANGELOG.md)；
  V2.20–V2.22fix（上游 v3.4 移植）的移植、发布与验证边界：[docs/PORT-V34-WIP.md](docs/PORT-V34-WIP.md)，
  V2.22fix 专项变更记录：[docs/V2.22fix-RELEASE.md](docs/V2.22fix-RELEASE.md)；
  可选固化的风险、历史实机证据与当前限制：[docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)；
  固化逐步操作指南：[docs/PERSIST-GUIDE.md](docs/PERSIST-GUIDE.md)；
  V2.10（上游 v3.3 移植）的历史记录：[docs/PORT-V33.md](docs/PORT-V33.md)；
  V2.00 的移植过程与设计记录：[docs/PORT-V200.md](docs/PORT-V200.md)。
- **主要移植来源与历史参考项目**的链接、版本与许可：见本页开头和 [NOTICE.md](NOTICE.md)。
- 整体许可 **GPL-3.0-only**；组件清单、旧 MIT 声明、字体 OFL 与第三方 LUT 说明：
  [LICENSE.md](LICENSE.md)、[licenses/](licenses/)。
- 随包 `lut/*.bin` 来自 YN-error/a7r3-toolkit ← dino2048/ZV-E10-Custom-LUT，GPL-3.0；
  来源与正确性说明见 [lut/NOTICE.md](lut/NOTICE.md)、[docs/LUT-PACKS.md](docs/LUT-PACKS.md)。
- 没有分发 Sony 固件、固件库或双显运行时载荷；默认主包不导入或运行固化安装器，所有 RAM 补丁不写 Flash。单独的可选固化包会按用户主动操作写入相机内部 Flash，来源、风险与卸载方法见包内文档及 [docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)。
