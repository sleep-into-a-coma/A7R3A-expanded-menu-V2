# dist — A7R3A 拓展菜单 V2.21（上游 v3.4 移植版）

> **V2.21（2026-12-29，上游 v3.4 移植版）**：在 V2.20（V2.10 基线 + WB 增强与
> USB 3.0 PTP RAW 直出）基础上修复 FL4 健康门竞态与 aspect43 启动崩溃，并实现 WB LPF
> 阻尼；`dist/addon_lut.so` 与 `dist/a7r3_fl4_r3a.ko` 为当前发布产物。
> **USB RAW 菜单不再置灰、可先开启并在 PC Remote 自动激活**；含固化健康标记与相册删除
> 确认弹窗上键修复；并已实际编入上游 `e6e04c8` 的原生 4:3 + JPEG 单独拍摄缓存修复
> （issue #1，R3A 偏移独立解析），并增加状态一致时的 no-op 启动守卫。2026-12-29 的固化
> 冷启动在本机 ILCE-7RM3A 通过：`ARMED_RC=0`、`STATE.BIN=OK slot=B seq=3`、
> `SDK_ASPECT43_NOOP=0`、`SDK_WB_READY=0x1`、`SDK_INSTALL_COMPLETE`，无 `SDK_FAULT`；
> LPF 阻尼已由用户真机复测通过。4:3 运行时切换与 JPEG 单独拍摄修复尚未单独真机复测；
> 手机实际 RAW 拉帧/预览仍未宣称验收；LIRO 暂停。完整边界见 `..\docs\PORT-V34-WIP.md`。
> **可选固化包默认不安装**：V2.21 Release 另附 `A7R3A-Persist-V2.21-Optional.zip`（PC only），
> 会写相机内部 Flash，可能因错误、不兼容或断电导致无法开机/变砖。默认一键注入与手机 APK
> 仍只做纯 RAM 注入，不会自动运行该包。包内 `97c1bb31…` + `6b6c7564…` 组合已通过
> 2026-12-29 真冷启动；2026-12-28 的 `d89bde13…` 为更早历史记录。详见
> `..\docs\PERSIST-OPTIONAL.md`。

| 文件 | 用途 | 大小 | SHA-256（前 16 位） |
|---|---|---:|---|
| `addon_lut.so` | 菜单模块（V2.21；WB 增强 / USB RAW / aspect43 修复与启动守卫 / 健康标记 / 删除弹窗修复） | 2,275,612 B | `97c1bb313af6ff87` |
| `a7r3_fl4_r3a.ko` | WB FL4 内核模块（4:3 / 视频 / 长曝 / WB_EXT + LPF 阻尼 / 健康探针竞态修复） | 50,944 B | `6b6c7564a1d8e10b` |
| `a7r3_dma.ko` | A7R3A 适配 DMA（PTP RAW slot tracking） | 10,512 B | `263e6b77dd5491ff` |

完整校验见 `SHA256SUMS.txt`。`dist\addon_lut.so` 与构建输出 `build\addon_lut.so`
是同一文件。一键注入优先使用 `build\addon_lut.so`，不存在时回退到 `dist\addon_lut.so`；
FL4 内核模块使用仓库根 `prebuilt\a7r3_fl4_r3a.ko`（与 `dist\a7r3_fl4_r3a.ko` 相同）。

## 版本与来源

- 版本：**V2.21**（2026-12-29，上游 v3.4 移植版），ILCE-7RM3A fw 1.00。
- 两个上游项目必须保留署名：
  - [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
    `v3.4`（tag `v3.4`，commit `64902c8747856ae42a625230e4c238352fc3fff5`），GPL-3.0。
  - [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
    `V1.80`（tag `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`），GPL-3.0。
- 整体许可 GPL-3.0-only；完整上游/第三方声明见 `..\NOTICE.md`、`..\LICENSE.md`。
- 独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>。
- 移植、发布与验证记录：`..\docs\PORT-V34-WIP.md`（文件名保留历史）；
  V2.10 的历史记录：`..\docs\PORT-V33.md`。

## 配套手机端

**A7R3A Injector 2.0.2**（包名 `com.a7r3a.otg`，versionCode 18）：
`A7R3A-Injector-Mobile-2.0.2.apk`，1,486,030 B，SHA-256
`f9a84ad4e085cbdf3bb54fdea3d45fd1c45f06710e0a95423327f764e681670d`。
APK 在 `..\A7R3A-OTG-Injector\dist\`，并作为 V2.21 Release 附件提供；内置
`97c1bb31…` addon、`6b6c7564…` FL4、A7R3A 适配 `a7r3_dma.ko` 与 loader；
界面改为可折叠侧栏 + 底部 `注入/监视/传输/设置` 四页，设置可读取本仓库
`update/manifest.json` 更新 addon/FL4/DMA；附带 6 个 LUT 包与 7 个 WAV 快门音效，
其中一个 LUT 可随注入进 RAM、LUT/WAV 可经用户授权的相机 SD 树写入。RAW 页含手机本地
ARW2 最新帧预览和“实时监看最新帧（不逐帧存盘）”模式。真机 UI/更新/资源/拉帧仍待复测。
当前 `update/manifest.json` 为 `20261229-v221-97c1bb31`（addon `97c1bb31…`、FL4 `6b6c7564…`），
与 2.0.2 内置载荷一致；2.0.0 及以上可在设置中检查更新获取同一载荷，无需重发 APK。
说明见 `..\docs\MOBILE-INJECT.md`、`..\A7R3A-OTG-Injector\docs\MOBILE-2.0.2.md` 与
`..\docs\PTP-RAW-R3A.md`；更新协议见 `..\update\README.md`。

## 验证状态

- `addon_lut.so` 强未定义符号 0（弱引用 3 个可空）；FL4/DMA 为当前 `prebuilt/` 中对应产物的同字节副本。
- **WB_EXT 核心与 LPF 阻尼**：A7R3A FL4 已能注入，日志 `SDK_WB_READY=1`，WB 核心经用户验证；
  V2.21 FL4 实现 FAST/SLOW/VERY_SLOW/FREEZE 阻尼，用户真机复测通过（日志不记录各档视觉效果）。
- **PTP RAW 相机端**：注入与启用日志 `SDK_PTP_RAW=READY/ON`、`BURST15_OK`、`HOOK_OK`；
  A7R3A 适配 DMA 的 dmesg 为 `armed=1`。**实际拉帧/PC 或手机端预览仍待验证**。
- **USB RAW 不置灰**：PTP 库未加载时菜单仍可操作并预先开启（`SDK_PTP_RAW=ON_PENDING_LIBS`）；
  `a7r3_ptp_raw_tick()` 检测到 `libInfraUsbCmn.so`/`libptp.so` 后自动执行 DMA 与 hooks 安装
  （`LIBS_READY`/`ON`/`HOOK_OK`）。`CONFIG.CFG` 的 `ptp_raw=1` 不再被就绪谓词跳过，
  可在启动时恢复为待激活状态。实际 RAW 拉帧与手机端预览仍待真机实测。
- **相册删除确认弹窗**：`pb_wave_key_cb` 在焦点模块报告原生弹窗抑制时不再截获 Up，
  `pb_wave_tick` 同时隐藏波形/清晰度评分；修复第一次上键先弹出波形、焦点与评分的问题
  （真机待复测）。
- V2.10 本轮在 ILCE-7RM3A fw 1.00 上实测：扩展菜单进入/切换与选项设置；
  “长按多选择器中央”呼出轮盘、松开中央保持、推摇杆选择/松开执行；Fn 模式
  原逻辑实测正常（MENU/C1~C4 未逐项复测）；实时取景波形浮窗菜单进出无卡顿、
  无旧菜单残留。
- **V2.21 真机启动**：`ARMED_RC=0`、`FL4_STEP=8`、`STATE=OK slot=B seq=3`，日志有
  `SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`、
  `BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`，无 `SDK_FAULT`。
  aspect43 的 4:3 运行时 `SET=1` 路径没有出现在本次日志中，仍需单独验证。
- 启动日志确认 v3.3 各模块初始化、LUT 包扫描、双显 V1 载荷与 VDF 钩子挂载。
- 未逐项实机验证：双重曝光实际拍摄、包围对焦侧栏、音频条避让、AI bridge、
  DISP/双显 V2 及其他 v3.3 新增 UI。
- V2.01/V2.02/V2.03 的 LUT 扫描修复保留；上游 v3.3 的 LUT 菜单仍为逐包切换，
  不包含 V1.80 的“全部”合并视图。
- 新增的圆盘/包围对焦字模已从 OFL-1.1 的 Source Han Sans SC 重新生成；强未定义符号检查通过。

## 固化与 Flash 风险

默认的一键注入与手机 APK 只做纯 RAM 注入，不写 Flash，拔电池即恢复。V2.21 Release
另附单独的 PC 可选固化包，**默认不安装**：它会把 ABI 2 持久 loader 写入相机内部
Flash 的 `/etc/A7R3PRE.SO` 与 `/etc/ld.so.preload`，并可能需另行授权用官方接口失效
`/dev/nflasha5` 的 WBI 休眠快照。**错误、兼容性失败、机型/固件不匹配或写入中断电，都
可能导致相机无法开机/变砖，严重时需服务模式或维修。**

该固化方案于 2026-12-28 用较早的 `d89bde13…` 插件实测冷启动成功；2026-12-29 的 V2.21
组合 addon `97c1bb31…` + FL4 `6b6c7564…` 再次真冷启动成功（`STATE=OK slot=B seq=3`）。
包内的 `1c1eeb23…`、V2.20 `426be539…` 及旧 FL4 等中间组合保留为历史记录。
完整危险警告、备份、失败恢复与卸载步骤见 `..\docs\PERSIST-OPTIONAL.md`，以及可选固化
包内的 `README.md`、`docs\ONE-CLICK-PERSIST.md`。不能接受风险者请不要使用固化包。

## USB RAW 直出配套 PC GUI（上游 v3.4）

`A7R3_PTP_Raw_GUI.exe` 是上游 v3.4 GitHub release 中的官方配套 GUI 资产（未在仓库
源码树中），32,146,513 B，SHA-256
`d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238`。
它是 `pc_ptp_raw.py` / `arw_dng.py` 的 CustomTkinter 前端（PyInstaller 打包，
内置 PyUSB/Tk），标题仍沿用 ILCE-7RM3，但使用相同的 PC Remote PID `0x0C33`
与 `0x9F01..0x9F05` PTP opcodes，可作为 A7R3A 的配套 PC 端工具。

当前构建的「USB RAW直出」菜单不再置灰：PTP 库未加载时可以先开启并记录为待激活，
切到 PC Remote 加载两库后自动完成 DMA/hooks 激活。
A7R3A 需要本文档同目录的 A7R3A 适配版 `a7r3_dma.ko`（槽跟踪 `armed=1`）。相机 USB 连接设为
PC Remote（A7R3A = `054C:0D9B`，R3 = `0x0C33`；libusb-win32 / libusb0）后运行 GUI；
官方 GUI 的 USB PID 输入框填 `0x0D9B`。命令行等价工具为
`pc_ptp_raw.py`（需 PyUSB）：`info` / `slots` / `watch --drain --watch-arw`。
详细状态、地址与验证记录见 `..\docs\PTP-RAW-R3A.md`。

## 与外部固化适配的兼容

`local/a7r3a_entry.c` 在原生菜单安装成功后额外输出一行 `SDK_INSTALL_COMPLETE`，供
外部 A7R3A 持久化 loader 的健康门识别；纯 RAM 注入时只是多一行日志，不改变菜单行为。
默认菜单源码与本目录不含固化/写 Flash 安装器；可选固化包是 Release 中单独的高风险附件。
