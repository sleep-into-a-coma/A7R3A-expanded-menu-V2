# A7R3A 上游 v3.4 移植 — V2.22fix 当前记录与历史验证（2026-12-30）

## 当前正式版：V2.22fix（2026-12-30）

> V2.22fix 仍为上游 v3.4 移植版，构建开关恢复为 `A7R3_FEAT_LIRO=1`、
> `A7R3_FEAT_WB_EXT=1`、`A7R3_FEAT_PTP_RAW=1`。当前正式 addon：
> `dist/addon_lut.so` / `build/addon_lut.so`，**2,434,076 B**，SHA-256
> `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`。
> FL4 `6b6c7564…`、DMA `263e6b77…`、ABI 2 loader `ffaabdd…` 未变。
>
> **代码变更**：恢复 LIRO“插灯曝光模拟”的 R3A converter table 与 mode 8；关闭开关时
> 不在设置 UI 回调线程中发送命令，也不在菜单仍打开时恢复，只有设置菜单关闭、回到实时取景
> 并稳定 300 ms 后由后台 tick 发送原厂 `mounted`（最多 8 次，确认后停止）；STAPLE 查询
> 对 FL4 `-EBUSY` 保留上次已验证状态；aspect43 启动恢复改为延迟重建，正常启动后的菜单内
> 运行时切换保留即时重建；正式 clean 构建删除了所有 C1 调试探针与已废弃的 Shot Result
> Preview 命令代码。
>
> **2026-12-30 真机记录（预清理测试构建）**：B 槽 `seq=8`、addon `6e10b446…`
> （2,437,404 B）冷启动：`STATE=OK slot=B seq=8`、`ARMED_RC=0`、`FL4_STEP=8`、
> `FL4_RC=0`、`SDK_INSTALL_COMPLETE`、无 `SDK_FAULT`、`LIRO_HOOKED=0x2`、
> `LIRO_MODE=0x8`。用户开启/关闭“插灯曝光模拟”正常，关闭日志命中
> `LIRO_RESTORE_DEFER → LIRO_RESTORE_WAIT_MENU → LIRO_RESTORE_SETTLE →
> LIRO_RESTORE_TRY=0x1 → LIRO_RESTORE_DONE=0x1`。之后移除 C1 研究探针并重建 clean
> 二进制 `5675fd9c…`（三次构建一致、无 PRB 标记、强未定义符号 0、回归检查通过）；该精确
> clean 二进制写入 A 槽 `seq=9` 后完成真冷启动：`STATE=OK slot=A seq=9`、
> `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、`SDK_INSTALL_COMPLETE`、无 `SDK_FAULT`、
> `LIRO_HOOKED=0x2`、`LIRO_MODE=0x8`、`LIRO_MENU=0`。详见
> [V2.22fix-RELEASE.md](V2.22fix-RELEASE.md)。
>
> **同步范围**：源码、`dist`、`build`、文档与 `update/manifest.json` 已同步为 V2.22fix；
> 并已重建 Android **2.0.2fix**（versionCode 19，内置 `5675fd9c…`）、可选固化 ZIP
> **A7R3A-Persist-V2.22fix-Optional.zip**、主发布 ZIP 与公开 GitHub Release。手机 APK 与
> 固化 ZIP 本轮只做离线校验；固化 ZIP 的安装器整套流程未重新真机执行；2.0.0+ 仍可通过
> Git 更新取得 V2.22fix addon。
>
> **历史说明**：下面保留 V2.21 的发布与验证记录（含当时 `A7R3_FEAT_LIRO=0`、LIRO 暂停、
> 固化冷启动和旧载荷哈希），这些均为历史事实，不代表 V2.22fix 当前状态。

## 历史：V2.21 验证与未完成发布草稿（2026-12-29）

> **V2.21 未作为公开 Release 发布**：tag `V2.21` 与真机验证记录保留，但当时 Release 一直
> 是不完整草稿，最终由当前 `V2.22fix` 发布取代。旧标签不改变公开 Release 历史。
>
> V2.21 仍为上游 v3.4 移植版（tag `v3.4`，commit
> `64902c8747856ae42a625230e4c238352fc3fff5`），在 V2.20（V2.10 上游 v3.3 基线 + 上游
> v3.4 的 WB_EXT、USB 3.0 PTP RAW 与 aspect43 JPEG 缓存修复）基础上修复两处真机启动问题，
> 并完成 WB LPF 阻尼。文件名中的 `WIP` 是历史命名，为保持链接兼容而保留。
>
> **2026-12-29 真机结果（固化冷启动）**：本机 ILCE-7RM3A（fw 1.00）以 addon `97c1bb31…` +
> FL4 `6b6c7564…` 完成启动，SD 状态为 `STATE.BIN=OK slot=B seq=3`，`ARMED_RC=0`、
> `FL4_STEP=8`、`FL4_RC=0`；`addon.log` 有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、
> `SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`，无 `SDK_FAULT`；
> 同时记录 `SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`。
> 用户真机复测通过。详细日志与两次失败根因见固化包
> `docs/REAL-DEVICE-RESULT-20261229.md` 与本仓库 [PERSIST-GUIDE.md](PERSIST-GUIDE.md) 第 6.3 节。
>
> **仍未宣称验收**：aspect43 的 4:3 运行时开启/关闭重建与 3:2 回退、JPEG 单独拍摄修复、
> PTP RAW 实际帧读取/手机预览/PC 传输、手机端 UI 与 Git 更新等本轮未重新真机复测；LIRO 暂停。
> 默认一键注入仍为纯 RAM；V2.21 未完成发布草稿曾附独立的 V2.21 高风险可选固化包，不会自动安装，
> 详见 [PERSIST-OPTIONAL.md](PERSIST-OPTIONAL.md)。

## V2.21 历史构建产物（未公开 Release）

- 分支/标签：`main`，发布标签 `V2.21`；构建开关：`A7R3_FEAT_LIRO=0`、`A7R3_FEAT_WB_EXT=1`、
  `A7R3_FEAT_PTP_RAW=1`。
- 发布 addon：`dist/addon_lut.so`（V2.20 `426be539…` + aspect43 启动守卫；USB RAW 不置灰/
  延迟激活 + 固化健康标记 + 相册删除弹窗上键修复 + aspect43 缓存重建/回退修复），
  2,275,612 B，SHA-256
  `97c1bb313af6ff8774ef59bdf0fa7cc29cad1f781ed057129c5e21783b9179b7`。
- WB FL4：`dist/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko`（WB LPF 阻尼 +
  ABI/STAT 健康探针竞态修复），50,944 B，SHA-256
  `6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`。
- A7R3A 适配 DMA：`prebuilt/a7r3_dma.ko`，10,512 B，SHA-256
  `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`（不变）。
- PC GUI：`dist/A7R3_PTP_Raw_GUI.exe`，32,146,513 B，SHA-256
  `d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238`（不变；内置 USB PID
  默认是 R3 的 `0x0C33`，A7R3A 必须在界面的 USB PID 输入框改填 **`0x0D9B`**）。
- 手机 APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.2.apk`，
  1,486,030 B，SHA-256
  `f9a84ad4e085cbdf3bb54fdea3d45fd1c45f06710e0a95423327f764e681670d`；
  内置 `97c1bb31…` addon、`6b6c7564…` FL4、DMA 与 loader。2.0.0 及以上也可通过 Git 更新
  取得同一载荷（`update/manifest.json` 为 `20261229-v221-97c1bb31`）。
- 可选固化包：`A7R3A-Persist-V2.21-Optional.zip`，15,850,716 B，SHA-256
  `c1c9c781de0191cb89e55b5349e743cdc22b90503334cdfa78b6a52b40558f42`。默认不安装。
- 历史版本：V2.20 的 addon `426be539…`（2,275,400 B）与 FL4 `1723b6bb…`（50,192 B）
  及手机 2.0.1 保留在各自历史 Release/tag 与 `docs/CHANGELOG.md`，不再作为当前推荐组合。

## 2026-12-29 真机验证记录

- **固化冷启动**：G: 槽 A 仍保留 2026-12-28 组合（`d89bde13…` + `1723b6bb…`）；V2.21
  addon/FL4 写入槽 B `seq=3`，manifest digest `f9dc683a1ee9bafb…`。成功日志位于制作机
  `E:\A7R3A\_wb_lpf_dump\addon.log`，另有 `a7r3_persist_smoke_result.txt`。
- **成功标记**：`ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、`FL4_AUX=1`、`TMPFS_RC=0`、
  `INIT_MS=220`、`TOTAL_MS=10950`；`addon.log` 有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、
  `SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`、`SDK_PTP_RAW=BURST15_OK`、
  `LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`，无 `SDK_FAULT`。
- **根因 1 — FL4 健康门竞态**：此前失败为 `ARMED_RC=13`（FAIL_HEALTH）且 `STATE=TRYING`；
  WB 扩展启用后菜单每 500 ms 查询 FL4，可能与 loader grace 后的 ABI/STAT 健康重探争写锁。
  新 FL4 让 ABI 探针直接返回不可变常量、STAT 探针在锁忙时跳过本次诊断并返回成功，其它
  控制保留写锁。该修复已随本次冷启动验证（`FL4_STEP=8` 且 `ARMED_RC=0`）。
- **根因 2 — aspect43 启动崩溃**：旧 addon `426be539…` 在已有配置含 `aspect43=0` 时重复执行
  `refresh_mprctrl_still_mgr()`，在 still-data 表就绪前 SIGSEGV（`ARMED_RC=12`、
  `SDK_FAULT=0xb`）。新 addon 在目标状态与当前一致时直接返回并记录
  `SDK_ASPECT43_NOOP=…`。`tools/check_aspect43_fix.py` 增加了源码守卫与二进制 NOOP 标记检查。
- **WB LPF 阻尼**：V2.21 FL4 在钩子侧实现 FAST/SLOW/VERY_SLOW/FREEZE，关闭/STOCK 时复位，
  LOCK 冻结；用户真机复测通过。日志不记录各档位视觉差异，本记录不补写未记录的档位实测数值。
- **源码/二进制校验**：addon 未定义强符号 0，`check_aspect43_fix.py` 通过；FL4 两次构建一致，
  SHA-256 `6b6c7564…`。产物与 `dist/SHA256SUMS.txt` 一致。

## V2.20 已做过的基线验证（历史）

- **WB_EXT 核心**：A7R3A FL4 WB 移植已能注入，日志 `SDK_WB_READY=1`；用户此前确认白平衡
  核心测试通过。
- **PTP RAW 相机端**：v34-ptp1 注入 `VERDICT: PASS`；`SDK_PTP_RAW=READY/ON`、
  `SDK_PTP_RAW=BURST15_OK`、`SDK_PTP_RAW=HOOK_OK`。A7R3A 适配 DMA 的 CamAif vtable 槽
  为 `0x646AB6B8`（Enable `0x63CC87BF` / Disable `0x63CC87E9`），dmesg 实测
  `a7r3_dma: ready ... armed=1`。
- **手机 1.3.1**：A7R3A 的 PC Control PID 是 **`0x0D9B`**（不是 R3 的 `0x0C33`）。PID 修正后
  已在真机连接到相机并读到 `INFO`、`SLOTS armed=1 write_seq=0`。
- **手机注入**：1.3.0 起 APK 随包上传 `a7r3_dma.ko` 到相机 `/tmp_bt/a7r3_dma.ko`；addon 的
  `a7r3_kmod_ensure_dma()` 优先读 `/tmp_bt`，失败才回退 SD。1.3.1 的连接日志说明这条
  手机注入/多步 PTP 链路可用。
- **V2.21 启动日志** 已再次记录 `BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`，
  但这只证明相机端激活与钩子挂载，不等同于帧传输成功。

## 尚未验证 / 限制（重要）

- **aspect43 运行时切换与 JPEG 单独拍摄**：上游 `e6e04c8` 的
  `CanvasSizeAcsr::CreateCanvasSizeTable()` / `MprCtrlStillMgr::GetBackupStillSize()`+
  `CreateStillData()` 缓存重建和关闭 4:3 时回退 3:2 已完整编入当前 addon；R3A 偏移来自本机
  v3.10 固件库符号/反汇编。2026-12-29 只验证了 `aspect43=0` 启动路径
  （`SDK_ASPECT43_NOOP=0`，无 `SDK_FAULT`），**没有真正开启/关闭 4:3 的 `SET=1` 记录，也尚未
  单独复测 JPEG 单独拍摄**。继续操作该选项前应单独测试。
- **PTP RAW 实际拉帧尚未成功验证**：
  - 1.3.1 在 `write_seq=0 / last_pa=0`（尚未拍照）时点“拉取最新一帧”，出现
    `USB bulk IN 超时 (wanted 12, got 0, result=-1)`；推测是相机 worker 的 `rearm_rx()`
    与手机下一条命令竞争。
  - 1.3.2 已加无帧保护（`last_pa==0` 不发 PULL_PA）和每个 PTP RESP 后 25ms 间隔，
    但还没有用户复测通过的报告。PC GUI/CLI 的实际 RAW 传输也没有成功记录。
- **手机端只保存 `.bin`**：保存的是相机 cRAW payload（典型 42,560,000 B），尚未在手机上封装
  `.ARW`/`.DNG`。`drain/fast_drain` 与 watch 性能未实测。
- **手机 2.0.2fix（离线验证，本轮未重新真机验收）**：版本码 19，内置当前 `5675fd9c…`
  addon 与 `6b6c7564…` FL4；应用代码、资源与 loader 相对 2.0.2 未改。单 Activity 的
  `AppShell` 提供
  折叠侧栏与底部 `注入/监视/传输/设置` 四页；`RawModuleView` 承载最新帧预览与存取流程，
  `Arw2Preview` 本地解码 1600×1064 预览。设置页可从 V2 `update/manifest.json` 更新
  addon/FL4/DMA；资源页支持一个 RAM LUT（`/tmp_bt/a7r3_looks.bin`）以及经 SAF 写入用户选择
  的相机 SD 的 LUT/WAV。离线构建、签名与载荷校验通过；详见
  `..\A7R3A-OTG-Injector\docs\MOBILE-2.0.2fix.md`（完整 UI/更新说明见 `MOBILE-2.0.0.md`）。
- **相册删除确认弹窗按键修复（离线构建，真机待测）**：弹窗期间不再让第一次上键被示波器页
  截获，并隐藏波形/清晰度评分。`pb_wave_key_cb`/`pb_wave_tick` 通过相册焦点模块的
  原生弹窗抑制状态判断；实机删除流程仍待复测。
- **USB RAW 延迟激活**：`ptp_raw=1` 配置恢复与早期菜单开启改为待激活，切 PC Remote 两库
  加载后由 tick 自动完成 DMA/hooks；2026-12-29 日志已到达 `HOOK_OK`，但完整交互（先开启、
  再切 PC Remote）仍按具体场景验收。
- **LIRO “插灯曝光模拟”**：V2.22fix 已恢复（`A7R3_FEAT_LIRO=1`）；关闭路径已通过用户
  真机开关测试。该方案开启态空闲时仍会让相机把外闪视为未接入，这是已知副作用。已废弃的
  “拍摄结果预览曝光”直接命令路线及其 C1 内存探针已从 local/vendor 源和正式二进制删除。
- **上游 v3.4 的其它变更未逐项适配/验证**：dual_hud EVF 保护、WB 增强的其它交互、
  menu/config 新增项等均缺少 A7R3A 逐项实测；不能把上游 R3 的验收结果套到 A7R3A。
- **可选固化包（高风险，默认不启用）**：当前附件
  `A7R3A-Persist-V2.22fix-Optional.zip` 会把 ABI 2 持久 loader 写进相机内部 Flash；
  写错/不兼容/中途断电可能使相机无法开机/变砖。包内最终 clean addon `5675fd9c…` +
  未变 FL4 `6b6c7564…` + loader 的载荷组合已于 2026-12-30 从 A 槽 `seq=9` 真冷启动；
  **该 ZIP 的安装器整套流程本轮未重新真机执行**。2026-12-29 V2.21 和 2026-12-28
  `d89bde13…` 为历史证据。手机 APK 不提供固化入口。详见
  [PERSIST-OPTIONAL.md](PERSIST-OPTIONAL.md)。
- `a7r3_dma.ko` 是**改常量后的预编译**模块（无源码）；仅适用于本机 fw 1.00 /
  build `37161_01.2021032401` 的 A7R3A，不能移植到 R3 或其它固件。
- 默认注入流程全程纯 RAM，不写 Flash/WBI/boot；只有用户主动运行单独的可选固化包
  才会进入写 Flash 流程。`host/r3a_inject.py` 的临时 900s 超时不进入提交。

## 下一步

1. 在真实 A7R3A 上单独复测 `aspect43` 运行时开启/关闭与 **原生 4:3 + JPEG 单独拍摄不再报
   空间不足、关闭 4:3 能回退 3:2**；同步保存对应日志。
2. 用手机 2.0.2fix 复测：UI/导航与设置→检查 Git 更新；选择相机 SD 根目录并写入 LUT/WAV；
   选择一个 RAM LUT 后注入，检查相机 LUT 页；再连接 →“监听新 RAW 帧并保存 .bin”或
   “实时监看最新帧”→ 在相机上按一次快门；检查 `write_seq`/`last_pa`、PULL 传递进度、
   `Pictures/A7R3A_RAW/shot_*.bin` 与手机最新帧预览。
3. 若仍超时或 `write_seq` 保持 0，继续查相机端 `a7r3_ptp_raw` 的 PULL 处理 /
   `a7r3_dma` 槽跟踪与手机 `PtpRawSession` 的命令时序。
4. 按需逐项验收 LPF 各档位视觉效果、相册删除确认弹窗、USB RAW 延迟激活完整交互及其它
   v3.4 增量；LIRO 开启态对闪光灯识别的副作用仍需在完整拍摄流程中单独确认。
5. 固化更新遵循 A/B 槽与 `STATE` 原则：先完整备份，再写另一槽并严格增加 `seq`，确认有效后
   用不带 `--force` 的 `recover`；不要盲目强制清除 `TRYING`。

## V2.20 历史发布记录

V2.20 于 2026-12-29 首次发布，是首个上游 v3.4 移植版：合入 WB_EXT、USB 3.0 PTP RAW 与
aspect43 缓存修复，FL4 为 `1723b6bb…`、addon 为 `426be539…`。V2.20 的逐项验证边界与当时
失败记录保留在 `docs/CHANGELOG.md`、固化包 `docs/REAL-DEVICE-RESULT-20261229.md` 及
Release V2.20 中。V2.21 只修复启动问题并实现 LPF，没有改变上游版本号声明。
