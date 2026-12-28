# dist — A7R3A 拓展菜单（v3.4 WIP / USB RAW 暂缓）

> **⚠️ WIP：当前 `main` 的上游 v3.4 移植仍未发正式版。**
> `dist/addon_lut.so` 与 `dist/a7r3_fl4_r3a.ko` 已同步到最新 WIP 候选（WB 核心、PTP RAW
> 代码在包内，但 **USB RAW 菜单项已临时置灰**，等待实际拉帧问题修复后再开放）。
> LIRO 暂停；WB LPF 阻尼未实现。完整状态见 `..\docs\PORT-V34-WIP.md`。

| 文件 | 用途 | 大小 | SHA-256（前 16 位） |
|---|---|---:|---|
| `addon_lut.so` | 菜单模块（v3.4 WIP；WB/PTP RAW 代码已编入，USB RAW 菜单置灰，含固化健康标记） | 2,265,976 B | `e4f4cb4e35daf483` |
| `a7r3_fl4_r3a.ko` | WB FL4 内核模块（4:3 / 视频 / 长曝 / WB_EXT 等） | 50,192 B | `1723b6bb0b4433b6` |

完整校验见 `SHA256SUMS.txt`。`dist\addon_lut.so` 与构建输出 `build\addon_lut.so`
是同一文件。一键注入优先使用 `build\addon_lut.so`，不存在时回退到 `dist\addon_lut.so`；
FL4 内核模块使用仓库根 `prebuilt\a7r3_fl4_r3a.ko`（与 `dist\a7r3_fl4_r3a.ko` 相同）。

## 版本与来源

- 版本：**V2.10**（2026-12-24，上游 v3.3 移植版），ILCE-7RM3A fw 1.00。
- 两个上游项目必须保留署名：
  - [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
    `v3.3`（commit `8edba593eebd1e2dd37880c0605f53574af8b410`），GPL-3.0。
  - [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
    `V1.80`（tag `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`），GPL-3.0。
- 整体许可 GPL-3.0-only；完整上游/第三方声明见 `..\NOTICE.md`、`..\LICENSE.md`。
- 独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>。
- 移植与验证记录：`..\docs\PORT-V33.md`。

## 配套手机端

**A7R3A Injector Mobile 1.3.2**（包名 `com.a7r3a.otg`，versionCode 12）：
`A7R3A-Injector-Mobile-1.3.2.apk`，1,185,387 B，SHA-256
`b8e58f96b90417057b0ccf63af27fcb3878a65d66b7abd399e00771cf7a0c311`。
APK 在 `..\A7R3A-OTG-Injector\dist\`，内置 v34-ptp2 `addon_lut.so`（WB + PTP RAW）、
WB FL4、A7R3A 适配 `a7r3_dma.ko` 与 loader，并新增「USB-C RAW 直传（实验）」页。
说明见 `..\docs\MOBILE-INJECT.md` 与 `..\docs\PTP-RAW-R3A.md`。

## 验证状态

- `addon_lut.so` 强未定义符号 0（弱引用 3 个可空）；WB FL4 为 WIP `prebuilt/a7r3_fl4_r3a.ko` 的同字节副本。
- **USB RAW 暂缓**：PTP RAW 相机端代码仍编入以保留后续修复基础，但界面强制置灰，且
  `a7r3_ptp_raw_set_enabled(1)` 在底层拒绝（包括旧 `CONFIG.CFG` 的恢复），不会误触发实验功能。
- V2.10 本轮在 ILCE-7RM3A fw 1.00 上实测：扩展菜单进入/切换与选项设置；
  “长按多选择器中央”呼出轮盘、松开中央保持、推摇杆选择/松开执行；Fn 模式
  原逻辑实测正常（MENU/C1~C4 未逐项复测）；实时取景波形浮窗菜单进出无卡顿、
  无旧菜单残留。
- 启动日志确认 v3.3 各模块初始化、LUT 包扫描、双显 V1 载荷与 VDF 钩子挂载。
- 未逐项实机验证：双重曝光实际拍摄、包围对焦侧栏、音频条避让、AI bridge、
  DISP/双显 V2 及其他 v3.3 新增 UI。
- V2.01/V2.02/V2.03 的 LUT 扫描修复保留；上游 v3.3 的 LUT 菜单仍为逐包切换，
  不包含 V1.80 的“全部”合并视图。
- 新增的圆盘/包围对焦字模已从 OFL-1.1 的 Source Han Sans SC 重新生成；强未定义符号检查通过。

## 固化与 Flash 风险

本版**不导入、不编译、不打包、不运行**上游 v3.3 的 persistent-entry / Flash
安装器。该路线会写 `/etc/A7R3PRE.SO`、`/etc/ld.so.preload`，并清零
`/dev/nflasha5` 前 64 字节（关闭 WBI 休眠快照）；它面向 A7R3 v3.10，
**A7R3A 未验证，破坏启动链可能导致相机无法开机/变砖**。本仓库只支持纯 RAM
注入，拔电池即恢复；请勿自行执行上游固化/写 Flash 流程。

## USB RAW 直出配套 PC GUI（上游 v3.4）

`A7R3_PTP_Raw_GUI.exe` 是上游 v3.4 GitHub release 中的官方配套 GUI 资产（未在仓库
源码树中），32,146,513 B，SHA-256
`d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238`。
它是 `pc_ptp_raw.py` / `arw_dng.py` 的 CustomTkinter 前端（PyInstaller 打包，
内置 PyUSB/Tk），标题仍沿用 ILCE-7RM3，但使用相同的 PC Remote PID `0x0C33`
与 `0x9F01..0x9F05` PTP opcodes，可作为 A7R3A 的配套 PC 端工具。

当前构建的「USB RAW直出」菜单项**故意置灰、不可开启**；下列流程仅在后续将
`A7R3_PTP_RAW_UI_GRAYED` 改为 0 并完成拉帧验收后适用。届时 A7R3A 需要
本文档同目录的 A7R3A 适配版 `a7r3_dma.ko`（槽跟踪 `armed=1`）。相机 USB 连接设为
PC Remote（`054C:0C33`，libusb-win32 / libusb0）后运行 GUI。命令行等价工具为
`pc_ptp_raw.py`（需 PyUSB）：`info` / `slots` / `watch --drain --watch-arw`。
详细状态、地址与验证记录见 `..\docs\PTP-RAW-R3A.md`。

## 与外部固化适配的兼容

`local/a7r3a_entry.c` 在原生菜单安装成功后额外输出一行 `SDK_INSTALL_COMPLETE`，供
外部 A7R3A 持久化 loader 的健康门识别；纯 RAM 注入时只是多一行日志，不改变菜单行为。
本仓库本身仍不包含、不分发固化/写 Flash 安装器。
