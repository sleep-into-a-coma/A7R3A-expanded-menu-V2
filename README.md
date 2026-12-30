# A7R3A 拓展菜单 V2.22fix（上游 v3.4 移植版）

> **开发分支状态（port/upstream-v361）**：上游 **v3.6.2** 的 A7R3A 移植已完成源码、
> addon 与 FL4 构建，版本页暂显 `V2.24-dev`。本分支保留 V2.22fix 的全部旧菜单/旧配置键
> 与关键 A7R3A 修复；v3.6.1 的五个新模块、BULB14 方案 A、LA-EA5 内核继续保留，并新增
> v3.6.2 的 RAW 处理旁路（`a7r3_raw_overrides`）及 A7R3A 专用 FL4 控制字 `0x7E67`。
> 详细对照、A7R3A 地址映射与验证边界见
> [docs/UPSTREAM-V362-PORT.md](docs/UPSTREAM-V362-PORT.md)。**这不是正式发布：候选已写入
> G 卡 A 槽 `seq=15`（B 槽已验证的 `seq=11` 保留作回退），已冷启动并完成一次
> “全部 RAW 旁路”实拍；RAW 像素统计已确认 PGA 133/128 增益旁路实际生效，其余四项待专项验收。
> `dist/` 仍为 V2.22fix。** 上游 v3.6.2 的
> `91da6e2` IndexPb 触摸增强依赖 R3 `viewUnified3/5.so`，A7R3A 上仍不启用该组钩子。

> **V2.22fix（2026-12-30，当前正式版）**：在 V2.21 基础上恢复 A7R3A LIRO
> “插灯曝光模拟”（`A7R3_FEAT_LIRO=1`，R3A converter table），并修复关闭功能时由设置菜单
> 内发送恢复命令引起的软卡死：关闭只在**设置菜单已关闭、回到实时取景并稳定 300 ms** 后，
> 由后台 tick 发送原厂 `mounted` 命令，保留有限重试与确认日志。另包含 STAPLE QUERY 的
> `-EBUSY` 抗瞬时锁争用、aspect43 启动延迟重建/菜单交互即时切换拆分，以及新增 LIRO
> 构建回归检查。V2.22fix **不再包含**已废弃的“拍摄结果预览曝光”命令或内存探针。
> 正式 addon：`dist/addon_lut.so`，2,434,076 B，SHA-256
> `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`；
> FL4 `6b6c7564…`、DMA `263e6b77…`、ABI 2 loader `ffaabdd…` 未变。
> 2026-12-30 已在本机 ILCE-7RM3A（fw 1.00）真机确认：启动状态 `OK`、
> `ARMED_RC=0`、`FL4_STEP=8`、无 `SDK_FAULT`；开启/关闭“插灯曝光模拟”正常，关闭时日志命中
> `LIRO_RESTORE_DEFER → WAIT_MENU → SETTLE → TRY=1 → DONE=1`。清除未发布调试探针后的
> 正式 clean 构建已完成三次一致构建、静态回归检查，并已写入 A 槽 `seq=9` 完成真冷启动：
> `STATE=OK slot=A seq=9`、`ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、无 `SDK_FAULT`。
> 详细记录见 [docs/V2.22fix-RELEASE.md](docs/V2.22fix-RELEASE.md)。
> **V2.22fix 完整发布**：主发布 ZIP、Android `2.0.2fix` APK、V2.22fix 可选固化 ZIP、
> 校验和与公开 GitHub Release 均按同一最终源码重建；Release 标签为
> [`V2.22fix`](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.22fix)。
> 手机 APK 为 `2.0.2fix` / versionCode 19，
> 内置最终 clean addon；可选固化 ZIP 使用同一 addon 与未变的 FL4/DMA/loader。
> 固化 ZIP 的安装器整套流程本轮未重新真机重跑，验证边界见
> [docs/V2.22fix-RELEASE.md](docs/V2.22fix-RELEASE.md)。
> **高风险可选固化**：写相机内部 Flash（`/etc/A7R3PRE.SO`、`/etc/ld.so.preload`）可能导致
> 无法开机/变砖。默认一键注入与手机 APK 仍只做纯 RAM 注入。详见
> [docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md) 与
> [docs/PERSIST-GUIDE.md](docs/PERSIST-GUIDE.md)。
> 以下保留 V2.10/V2.20/V2.21 基线功能表和历史验证记录，不代表每个 v3.4 增量都已验收。

> 适用机型：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`。  
> 其它机型偏移不同，注入器会拒绝注入。  
> **默认流程：纯 RAM 注入 · 不写 Flash · 不改固件文件 · 拔电池即完全恢复。**
> 可选固化包是独立的例外，风险见上。

独立开源仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：**GPL-3.0-only**（见 [LICENSE](LICENSE)、[LICENSE.md](LICENSE.md)、[NOTICE.md](NOTICE.md)）。

> **V2.10 历史版本（2026-12-24，上游 v3.3 移植版）**：核心菜单与功能上游升级到 v3.3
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

## 两个上游项目

本独立版建立在以下两个上游项目之上，特此明确署名：

1. **核心菜单与功能上游**：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)  
   `v3.4`（tag `v3.4`，commit `64902c8747856ae42a625230e4c238352fc3fff5`），GPL-3.0。\
   `vendor/upstream-src/` 为该源码树的 A7R3A 移植分支，包含菜单、触摸、相册/实时取景示波器、对焦、校色、视频、双曝光、圆盘菜单，以及 v3.4 新增的白平衡增强（WB_EXT）与 USB 3.0 PTP RAW 直出模块；默认主包只移植相机端 RAM 功能，未导入上游桌面端和固化安装器。可选固化包作为单独的高风险附件分发。
2. **A7R3A 移植上游**：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)  
   **V1.80**（标签 `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12），GPL-3.0。  
   本版沿用其 ILCE-7RM3A 偏移表、RAM 注入链路、驱动自动化，以及 LUT/WiFi/B门/STAPLE/实时浮窗等 R3A 侧基础。

旧版 V1.80 文件中的 MIT 声明保存在 [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)；完整来源与第三方素材说明见 [NOTICE.md](NOTICE.md)。本项目为独立第三方修改，与 Sony 及上述两个上游项目均无从属或背书关系。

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
- **手机注入器**：**A7R3A Injector 2.0.2fix**（包名 `com.a7r3a.otg`，versionCode 19；APK `A7R3A-Injector-Mobile-2.0.2fix.apk`，1,543,374 B，SHA-256 `02d30111a1c35c10a6e9f5d68484033fe0a553c6f4fd4395db45d9ea78f7ecbd`），内置 V2.22fix 的 addon `5675fd9c…`、FL4 `6b6c7564…`、DMA 与 loader。它使用原调试证书且 versionCode 更高，按设计可覆盖旧版安装；本轮只做了离线构建与校验，未在手机上重新安装测试。Android 2.0.0+ 仍可通过 Git `update/manifest.json` 取得同一载荷。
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

1. 从 [V2.22fix Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.22fix)
   单独下载 `A7R3A-Persist-V2.22fix-Optional.zip`（15,969,473 B，SHA-256
   `15f4c32a6e4babd27ed2020d36bd19698077574b7d6960b6344c1ff4436e642a`），完整解压；
   先读包内 `README.md` 与
   `docs\ONE-CLICK-PERSIST.md`。
2. 双击 **`一键固化.cmd`**。它会申请管理员权限并明确警告：固化会写相机内部 Flash，
   **失败或中途断电可能使相机无法启动/变砖，严重时需服务模式或维修**；只有输入 `AGREE`
   （必要时再输入 `YES`）才会继续。脚本会在首次实际写入前做只读全量 `nflasha10` 备份。
3. V2.22fix 包内最终 clean addon `5675fd9c…` + FL4 `6b6c7564…` + ABI 2 loader 的
   载荷组合已于 2026-12-30 从 A 槽 `seq=9` 完成真冷启动；**本可选 ZIP 的安装器整套流程
   本轮未重新真机重跑**。历史 2026-12-29 V2.21 可选包与 2026-12-28 `d89bde13…` 的成功
   记录保留作历史证据。需要清理/回滚时按包内指南使用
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
`tools/check_aspect43_fix.py`、LIRO 回归检查 `tools/check_liro_fix.py` 与 v3.6.2 移植对照
`tools/check_v361_carry.py`。没有相机 sysroot 固件库时会按 freestanding 方式
链接，要求强未定义符号为 0；`sysroot/README.md` 说明了可选链接环境。

字模（仅在修改中文文案时需要）由 OFL-1.1 的 Source Han Sans SC 生成：

```powershell
python tools\gen_lut_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_dcal_font.py   --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_radial_menu_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
python tools\gen_fb_view_font.py --font-bold <SourceHanSansSC-Bold.otf> --font-regular <SourceHanSansSC-Regular.otf>
```

### 上游 v3.6.2 开发候选产物（port/upstream-v361）

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `build/addon_lut.so` | 3,006,712 B | `5a0f1a699e6a14eeacf45bcfb240e0c20faa6a4a615736d9e79fe19907c2d5b0` |
| `build/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 56,724 B | `124ede2871109b2ac8fcc64ec7e2aa2bc44387292bd25aaf42a5e1afe2b3547a` |
| `build/a7r3_laea5_af_r3a.ko` / `prebuilt/a7r3_laea5_af_r3a.ko` | 5,040 B | `542d351da92eb1e98c1d77aa4c836746697c0e23e862070d4300025283aacfe8` |

LA-EA5 内核模块需单独放到卡上 `A7R3EXT\LAEA5_AF.KO`；addon 初始化时不会自动装载它，
只在 LA-EA5 菜单项开启时按需加载。本次 G 卡部署已写入该文件。`dist/` 与
`update/manifest.json` 尚未切换到开发候选。当前部署在 A 槽 `seq=15`（plugin + 修正后的 FL4），
B 槽 `seq=11` 仍是已验证的 v3.6.1 回退；A 槽旧的 V2.22fix 槽已被覆盖，写前快照位于
`E:\A7R3A\persist-backups\pre-rawov-fix-20261230-211648\A7R3EXT`。

### V2.22fix 产物（仍保存在 `dist/`，未切换到开发候选）

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 2,434,076 B | `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39` |
| `dist/a7r3_fl4_r3a.ko` | 50,944 B | `6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32` |
| `dist/a7r3_dma.ko` / `prebuilt/a7r3_dma.ko` | 10,512 B | `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d` |
| `dist/A7R3_PTP_Raw_GUI.exe` | 32,146,513 B | `d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238` |

`dist/SHA256SUMS.txt` 记录了 `dist/` 中正式文件的完整校验值。构建要求：
`addon_lut.so` 强未定义符号 0（弱引用 3 个允许可空）；内核模块为 ARM ET_REL，
`e_flags=0x05000200`。

V2.22fix Release 另附以下重建产物；校验和文件也在同一 Release：

| Release 附件 | 大小 | SHA-256 |
|---|---:|---|
| `A7R3A-Injector-Mobile-2.0.2fix.apk`（versionCode 19） | 1,543,374 B | `02d30111a1c35c10a6e9f5d68484033fe0a553c6f4fd4395db45d9ea78f7ecbd` |
| `A7R3A-Persist-V2.22fix-Optional.zip`（高风险，默认不安装） | 15,969,473 B | `15f4c32a6e4babd27ed2020d36bd19698077574b7d6960b6344c1ff4436e642a` |
| `A7R3A-ExpandedMenu-V2.22fix.zip`（源码/发布主包） | 见 Release 校验文件 | 见 Release 校验文件 |

手机 APK 内置 V2.22fix addon、原 FL4/DMA/loader；它沿用原调试证书并提高 versionCode，
按设计可覆盖旧版安装，但本轮未在手机上重新安装测试。手机端 2.0.0 及以上仍可通过 Git
更新 `update/manifest.json` 取得同一载荷，无需重装 APK。

### Android 注入包更新（Git 下发）

手机端 **A7R3A Injector 2.0.0 及以上** 可从本仓库读取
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
  V2.20–V2.22fix（上游 v3.4 移植）的移植、发布与验证边界：[docs/PORT-V34-WIP.md](docs/PORT-V34-WIP.md)，
  V2.22fix 专项变更记录：[docs/V2.22fix-RELEASE.md](docs/V2.22fix-RELEASE.md)；
  可选固化的风险、历史实机证据与当前限制：[docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)；
  固化逐步操作指南：[docs/PERSIST-GUIDE.md](docs/PERSIST-GUIDE.md)；
  V2.10（上游 v3.3 移植）的历史记录：[docs/PORT-V33.md](docs/PORT-V33.md)；
  V2.00 的移植过程与设计记录：[docs/PORT-V200.md](docs/PORT-V200.md)。
- **两个上游项目**的链接、版本与许可：见本页开头和 [NOTICE.md](NOTICE.md)。
- 整体许可 **GPL-3.0-only**；组件清单、旧 MIT 声明、字体 OFL 与第三方 LUT 说明：
  [LICENSE.md](LICENSE.md)、[licenses/](licenses/)。
- 随包 `lut/*.bin` 来自 YN-error/a7r3-toolkit ← dino2048/ZV-E10-Custom-LUT，GPL-3.0；
  来源与正确性说明见 [lut/NOTICE.md](lut/NOTICE.md)、[docs/LUT-PACKS.md](docs/LUT-PACKS.md)。
- 没有分发 Sony 固件、固件库或双显运行时载荷；默认主包不导入或运行固化安装器，所有 RAM 补丁不写 Flash。单独的可选固化包会按用户主动操作写入相机内部 Flash，来源、风险与卸载方法见包内文档及 [docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md)。
