# A7R3A 上游 v3.4 移植 — V2.20 发布与验证记录（2026-12-29）

> **V2.20 已于 2026-12-29 正式发布**：[Release V2.20](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.20)。
> 本版在 V2.10（上游 v3.3）基线上合入上游 v3.4（tag `v3.4`，commit
> `64902c8747856ae42a625230e4c238352fc3fff5`）的 WB_EXT、USB 3.0 PTP RAW 和
> aspect43 JPEG 缓存修复。WB 核心与 USB RAW **相机端注入链路**已验证；实际拉帧/
> 手机预览、aspect43 JPEG 单独拍摄等真机复测仍未完成，边界见下文。
> 文件名中的 `WIP` 是历史命名，为保持链接兼容而保留。
> **「USB RAW直出」不再置灰、支持先开启并在 PC Remote 自动激活**；手机 2.0.1
> 已内置当前修复 addon，并含现代 UI、Git 更新、可选 LUT/WAV 与最新帧预览；
> 手机实际拉帧/预览仍待验证。默认一键注入仍为纯 RAM；V2.20 Release 另附独立的
> 高风险可选固化包，不会自动安装，详见 [PERSIST-OPTIONAL.md](PERSIST-OPTIONAL.md)。

## V2.20 发布产物

- 分支/标签：`main`，发布标签 `V2.20`；构建开关：`A7R3_FEAT_LIRO=0`、`A7R3_FEAT_WB_EXT=1`、
  `A7R3_FEAT_PTP_RAW=1`。
- 发布 addon：`dist/addon_lut.so`（USB RAW 不置灰/延迟激活 + 固化健康标记 + 相册删除
  弹窗上键修复 + **aspect43 缓存重建/回退修复**），2,275,400 B，SHA-256
  `426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`。
  上一版 `1c1eeb23…`（2,267,608 B）是手机 APK 2.0.0 的内置载荷；`d89bde13…`
  （2,265,592 B）是先前实机固化验证版；更早的 `build/v34-ptp2`（2,266,664 B）均为历史构建。
  `update/manifest.json` 为 `20261229-aspect43-426be539`，与 2.0.1 内置载荷一致。
- WB FL4：`prebuilt/a7r3_fl4_r3a.ko`，50,192 B，SHA-256
  `1723b6bb0b4433b6cbcab86c62e08ed0c9d6be9254a78c7217a468f3dbffe02e`。
- A7R3A 适配 DMA：`prebuilt/a7r3_dma.ko`，10,512 B，SHA-256
  `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`。
- 手机 APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.1.apk`，
  1,486,030 B，SHA-256
  `29a809dfe17b226429d58c0288d1f06324c46fff4ab8ac4c2d08e004573d9966`；
  内置当前 `426be539…` addon、WB FL4、DMA 与 loader。2.0.0 APK 仍为
  2,267,608 B addon 的历史构建，但可通过 Git 更新取得同一修复。
- PC GUI：`dist/A7R3_PTP_Raw_GUI.exe`（上游 v3.4 release 官方资产；内置 USB PID 默认是
  R3 的 `0x0C33`，A7R3A 必须在界面的 USB PID 输入框改填 **`0x0D9B`**）。
- `dist/addon_lut.so`、`dist/a7r3_fl4_r3a.ko`、`dist/a7r3_dma.ko` 与 PC GUI 为 V2.20
  发布产物（WB FL4；USB RAW 不置灰/延迟激活）；手机 2.0.1 已内置 aspect43 修复版
  `426be539…`。2.0.0 也能在设置中通过 Git manifest 更新同一 addon，无需重发 APK。
  手机 2.0.x 还含现代 UI、可选 LUT/WAV、最新帧预览与删除弹窗上键修复。详细状态见
  `docs/PTP-RAW-R3A.md`、`docs/MOBILE-INJECT.md`。

## 已经做过 / 实测过的

- **WB_EXT 核心**：A7R3A FL4 WB 移植已能注入，日志 `SDK_WB_READY=1`；用户此前确认
  白平衡核心测试通过。
- **PTP RAW 相机端**：v34-ptp1 注入 `VERDICT: PASS`；`SDK_PTP_RAW=READY/ON`、
  `SDK_PTP_RAW=BURST15_OK`、`SDK_PTP_RAW=HOOK_OK`。A7R3A 适配 DMA 的
  CamAif vtable 槽已改为 `0x646AB6B8`（Enable `0x63CC87BF` / Disable `0x63CC87E9`），
  dmesg 实测 `a7r3_dma: ready ... armed=1`。
- **手机 1.3.1**：A7R3A 的 PC Control PID 是 **`0x0D9B`**（不是 R3 的 `0x0C33`）。
  PID 修正后已在真机连接到相机并读到 `INFO`、`SLOTS armed=1 write_seq=0`。
- **手机注入**：1.3.0 起 APK 随包上传 `a7r3_dma.ko` 到相机 `/tmp_bt/a7r3_dma.ko`；
  addon 的 `a7r3_kmod_ensure_dma()` 优先读 `/tmp_bt`，失败才回退 SD。
  1.3.1 的连接日志说明这条手机注入/多步 PTP 链路可用。

## 暂时未完善 / 尚未验证（重要）

- **aspect43 JPEG 缓存修复（已编入当前 addon，真机待测）**：上游 `e6e04c8` 的
  `CanvasSizeAcsr::CreateCanvasSizeTable()` / `MprCtrlStillMgr::GetBackupStillSize()`+
  `CreateStillData()` 缓存重建和关闭 4:3 时回退 3:2 已完整编入当前 `426be539…`。
  R3A 偏移来自本机 v3.10 固件库符号/反汇编；旧的 `local/modules/a7r3_aspect43.c`
  覆盖已移除，避免再次遮蔽上游修复。**尚未在真实 A7R3A 上复测原生 4:3 + JPEG 单独拍摄**。
- **WB LPF 阻尼档位未实现**：`wb_control` 接收 `lpf_mode` 但当前不改任何 LPF 表，
  返回 `lpf_applied=0`；菜单里的阻尼选项暂时没有效果。WB 的其它核心功能不等于
  全量验收。
- **PTP RAW 实际拉帧尚未成功验证**：
  - 1.3.1 在 `write_seq=0 / last_pa=0`（尚未拍照）时点“拉取最新一帧”，出现
    `USB bulk IN 超时 (wanted 12, got 0, result=-1)`；推测是相机 worker 的
    `rearm_rx()` 与手机下一条命令竞争。
  - 1.3.2 已加无帧保护（`last_pa==0` 不发 PULL_PA）和每个 PTP RESP 后 25ms 间隔，
    但**还没有用户复测通过的报告**。PC GUI/CLI 的实际 RAW 传输也没有成功记录。
- **手机端只保存 `.bin`**：保存的是相机 cRAW payload（典型 42,560,000 B），
  尚未在手机上封装 `.ARW`/`.DNG`。`drain/fast_drain` 与 watch 性能未实测。
- **手机 2.0.1（离线验证，真机待测）**：版本码 17，内置当前 `426be539…` addon；相对
  2.0.0 只更新菜单载荷与版本/发布文档，应用代码、资源和 loader 不变。单 Activity 的
  `AppShell` 提供折叠侧栏与底部
  `注入/监视/传输/设置` 四页；`RawModuleView` 承载最新帧预览与存取流程，`Arw2Preview`
  本地解码 1600×1064 预览。设置页可从 V2 `update/manifest.json` 更新 addon/FL4/DMA；
  资源页支持一个 RAM LUT（`/tmp_bt/a7r3_looks.bin`）以及经 SAF 写入用户选择的相机 SD
  的 LUT/WAV。离线构建、资源和 Java 检查通过，但 **UI、Git 更新、SAF 写入、RAM LUT
  与拍照→拉帧→显示均尚未真机验收**；详见
`..\A7R3A-OTG-Injector\docs\MOBILE-2.0.1.md`（完整 UI/更新说明见 `MOBILE-2.0.0.md`）。
- **相册删除确认弹窗按键修复（离线构建，真机待测）**：弹窗期间不再让第一次上键被示波器页
  截获，并隐藏波形/清晰度评分。`pb_wave_key_cb`/`pb_wave_tick` 通过相册焦点模块的
  原生弹窗抑制状态判断；实机删除流程仍待复测。
- **USB RAW 延迟激活（离线构建，真机待测）**：`ptp_raw=1` 配置恢复与早期菜单开启改为
  待激活，切 PC Remote 两库加载后由 tick 自动完成 DMA/hooks；尚未真机验收。
- **LIRO / 拍摄结果预览**：按用户明确要求暂停。`LIRO=0` 未编入当前构建；
  `vendor/upstream-src/modules/a7r3_liro.c` 中仍留有未验证的内存快照探针代码，
  不要视为可用功能。
- **上游 v3.4 的其它变更未逐项适配/验证**：dual_hud EVF 保护、WB 增强的其它交互、
  menu/config 新增项等均缺少 A7R3A 逐项实测；
 不能把上游 R3 的验收结果套到 A7R3A。
- **发布不等于逐项验收**：V2.20 与手机 2.0.1 已发布，但上列真机边界仍未完成；
  issue #1 的 aspect43 修复也仍需真实相机 JPEG 单独拍摄复测。请把已发布状态与验证范围
  分开理解。
- **可选固化包（高风险，默认不启用）**：PC-only 附件 `A7R3A-Persist-V2.20-Optional.zip`
  会把 ABI 2 持久 loader 写进相机内部 Flash；写错/不兼容/中途断电可能使相机无法开机/变砖。
  2026-12-28 实机成功的是较早的 `d89bde13…` 插件；当前 V2.20 的 `426be539…` 固化组合
  仅离线校验，尚未真机复测。手机 APK 不提供固化入口。详见 [PERSIST-OPTIONAL.md](PERSIST-OPTIONAL.md)。
- `a7r3_dma.ko` 是**改常量后的预编译**模块（无源码）；仅适用于本机 fw 1.00 /
  build `37161_01.2021032401` 的 A7R3A，不能移植到 R3 或其它固件。
- 默认注入流程全程纯 RAM，不写 Flash/WBI/boot；只有用户主动运行单独的可选固化包
  才会进入写 Flash 流程。`host/r3a_inject.py` 的临时 900s 超时不进入提交。

## 下一步

1. 用手机 2.0.1 复测：UI/导航与设置→检查 Git 更新；选择相机 SD 根目录并写入 LUT/WAV；
   选择一个 RAM LUT 后注入，检查相机 LUT 页；**在真实 A7R3A 上复测原生 4:3 +
   JPEG 单独拍摄不再报空间不足、关闭 4:3 能回退 3:2**；再连接 →“监听新 RAW 帧并保存 .bin”或
   “实时监看最新帧”→ 在相机上按一次快门；
   检查 `write_seq`/`last_pa`、PULL 传递进度、`Pictures/A7R3A_RAW/shot_*.bin` 与手机最新帧预览。
2. 若仍超时或 `write_seq` 保持 0，继续查相机端 `a7r3_ptp_raw` 的 PULL 处理 /
   `a7r3_dma` 槽跟踪与手机 `PtpRawSession` 的命令时序。
3. 实现 WB LPF 阻尼表；随后才考虑恢复 LIRO / 拍摄结果预览探针。
4. 根据真机结果更新验证记录；若 aspect43 仍复现，请带着日志到 issue #1 继续跟踪。
5. 若用户愿意承担风险并保留好备份，再另行验证可选固化包的当前 `426be539…` 组合；
   固化冷启动验收不能由默认 RAM 注入或历史 `d89bde13…` 记录替代。
