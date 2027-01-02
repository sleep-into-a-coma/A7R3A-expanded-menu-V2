# 版本更新记录（完整历史）

> 适用：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`
> 最近几版在 [README](../README.md) 里，这里保留全部历史。

---

## V2.25（2027-01-02，上游 v3.7.3）

修复移植候选版机背校色置灰，新增对焦区域限制、AED 加速和动态模型扫描，更新波形、USB 传输、B 门和配套模块。机主确认 A17 候选版校色测试成功。配套 Android 2.0.4 及独立可选固化包。详见 [发布说明](V2.25-RELEASE.md)。

## V2.24（2027-01-01，上游 v3.6.2）

新增五项 RAW 处理旁路、后台 FTP、Gyroflow v2.0、视觉自动抓拍、10MP 像素合并和 LA-EA5 增强，更新 14-bit B 门。
候选版已经冷启动和 RAW 实拍验证，PGA 已有像素证据。正式版仅做离线复核。
Android 2.0.3 和独立可选固化包使用相同的插件与 FL4。详见 [发布说明](V2.24-RELEASE.md)。


## V2.22fix（2026-12-30，上游 v3.4 移植版）

**恢复 LIRO“插灯曝光模拟”并修复关闭时软卡死；STAPLE `-EBUSY` 容忍；aspect43 启动/运行时路径拆分**

- **发布形式**：这是 V2.22 的 `fix` 后缀重建发布，源码/载荷版本号不变；重新生成主发布 ZIP、
  Android APK、可选固化 ZIP、校验和与公开 GitHub Release。
- **当前正式 addon**：`dist/addon_lut.so`，2,434,076 B，SHA-256
  `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`；FL4
  `6b6c7564…`、DMA `263e6b77…`、ABI 2 loader `ffaabdd…` 未变。构建开关为
  `A7R3_FEAT_LIRO=1`、`A7R3_FEAT_WB_EXT=1`、`A7R3_FEAT_PTP_RAW=1`。
- **LIRO 恢复**：使用 A7R3A converter table 与 libObj/libMWF/viewUnified2 偏移，保留 mode 8
  命令路径。新增 `tools/check_liro_fix.py`，在 `build.ps1` 中作为回归检查运行。
- **关闭卡死修复**：旧恢复逻辑在设置菜单内发送 `mounted`，导致相机 UI 卡死。V2.22fix 关闭时
  只登记待恢复状态；tick 等到设置菜单关闭、回到实时取景并稳定 300 ms 后才发送原厂
  `mounted`，保留 8 次上限和确认日志。
- **真机证据（2026-12-30）**：预清理测试构建 6e10b446…（2,437,404 B）在 B 槽 seq=8 冷启动
  成功（`ARMED_RC=0`、`FL4_STEP=8`、无 `SDK_FAULT`）；用户开启/关闭正常，日志命中
  `LIRO_RESTORE_DEFER → WAIT_MENU → SETTLE → TRY=1 → DONE=1`。之后从正式源码移除 C1
  内存探针并重建 clean 二进制 5675fd9c…（三次构建一致，静态检查通过）。clean 二进制写入
  A 槽 seq=9 后完成真冷启动：`STATE=OK slot=A seq=9`、`ARMED_RC=0`、`FL4_STEP=8`、
  `FL4_RC=0`、无 `SDK_FAULT`；`LIRO_HOOKED=0x2`、`LIRO_MODE=0x8`、`LIRO_MENU=0`。
- **STAPLE**：菜单实时 QUERY 遇到 FL4 非阻塞写锁返回 `-EBUSY` 时保留上次已验证状态，不再
  因 WB 周期轮询短暂占锁而误置灰；真正站点/ABI 失败仍清除 ready。
- **aspect43**：启动配置恢复不再直接执行 `refresh_mprctrl_still_mgr()`，改为缓存失效 +
  pending，打开画幅/影像尺寸菜单后刷新；相机正常启动后菜单内切换仍保持即时刷新。
- **清理与发布重建**：从 local 与 vendor 源及正式二进制中删除“not for release”的 C1 内存
  快照探针（不再写 `PRB_*.BIN`）；不会注册 C1 调试回调。已同步源码、`dist`、`build`、文档
  与 `update/manifest.json`；并按同一最终源码重建 Android **2.0.2fix**（versionCode 19，
  1,543,374 B，SHA-256 `02d30111…ecbd`，内置 `5675fd9c…`）、可选固化 ZIP
  **A7R3A-Persist-V2.22fix-Optional.zip**（15,969,473 B，SHA-256 `15f4c32a…e642a`）和
  公开 `V2.22fix` Release。手机端仍可经 Git `update/manifest.json` 取得当前载荷；
  APK 与固化 ZIP 本轮只做离线校验，未新增手机真机/整套固化安装器真机验收。
- **已知边界**：LIRO 开启态空闲时仍会让相机把外闪视为未接入，这是原方案固有副作用；关闭
  后需退出设置菜单返回实时取景才会延迟恢复。Shot Result Preview 直接命令试验线与探针
  均已删除。PTP RAW 实际拉帧/手机预览/PC 传输、aspect43 运行时切换与 JPEG 单拍、STAPLE
  置灰竞态仍待逐项现场复测。

## V2.21（2026-12-29，上游 v3.4 移植版）

**LPF 阻尼完成；修复 FL4 健康门竞态与 aspect43 启动崩溃；固化真冷启动与手机 APK 2.0.2**

- **版本定位**：仍为上游 v3.4 移植版（tag `v3.4`，commit
  `64902c8747856ae42a625230e4c238352fc3fff5`），在 V2.20 基础上修复两处真机启动问题并
  完成 WB LPF 阻尼；构建开关仍为 `A7R3_FEAT_LIRO=0`、`A7R3_FEAT_WB_EXT=1`、
  `A7R3_FEAT_PTP_RAW=1`。不回退或改写上游版本声明。
- **真机结果（2026-12-29，ILCE-7RM3A fw 1.00）**：addon `97c1bb31…` + FL4 `6b6c7564…`
  完成固化真冷启动，`STATE.BIN=OK slot=B seq=3`、`ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、
  `FL4_AUX=1`、`TMPFS_RC=0`；`addon.log` 有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、
  `SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`、
  `SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`，无
  `SDK_FAULT`。用户真机复测通过。
- **FL4 健康门竞态修复**：旧 FL4 `1723b6bb…` 在 WB 扩展启用、菜单每 500 ms 查询 FL4 时，
  可能与 loader grace 后的 ABI/STAT 健康重探争写锁并返回 `EBUSY`，使本次启动以
  `ARMED_RC=13`（FAIL_HEALTH）结束并留下 `STATE=TRYING`。新 FL4 让 ABI 探针直接返回不可变
  常量、STAT 探针在锁忙时跳过本次诊断并返回成功，其它控制仍使用写锁。
- **aspect43 启动守卫**：旧 addon `426be539…` 在已有配置含 `aspect43=0` 时，启动应用配置
  阶段重复调用关闭路径 `refresh_mprctrl_still_mgr()`，在 still-data 表就绪前 SIGSEGV
  （`ARMED_RC=12`、`SDK_FAULT=0xb`、PC `0x4049714`）。`local/modules/a7r3_aspect43.c` 加入
  目标状态与当前一致时 no-op 的守卫并记录 `SDK_ASPECT43_NOOP=…`；
  `tools/check_aspect43_fix.py` 增加守卫源码与二进制 NOOP 标记检查。
- **WB LPF 阻尼**：FL4 钩子侧实现 FAST/SLOW/VERY_SLOW/FREEZE，关闭/STOCK 时复位，
  LOCK 冻结；`wb_lpf_applied` 反馈已应用档位。用户真机复测通过；日志无法证明各档位的
  视觉差异，本记录不补写未记录的档位实测数值。
- **发布产物**：addon `dist/addon_lut.so` 2,275,612 B，SHA-256
  `97c1bb313af6ff8774ef59bdf0fa7cc29cad1f781ed057129c5e21783b9179b7`；
  FL4 `dist/a7r3_fl4_r3a.ko` 与 `prebuilt/a7r3_fl4_r3a.ko` 50,944 B，SHA-256
  `6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`；
  DMA `263e6b77…`、PC GUI `d62602a7…` 与 ABI 2 loader 不变。`dist/SHA256SUMS.txt`
  已同步（`pc_ptp_raw.py`/`arw_dng.py` 仍按 LF blob 记录）。
- **手机 APK 2.0.2**：versionCode 18，内置 addon `97c1bb31…` 与 FL4 `6b6c7564…`，
  APK `..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.2.apk`，1,486,030 B，SHA-256
  `f9a84ad4e085cbdf3bb54fdea3d45fd1c45f06710e0a95423327f764e681670d`，沿用同一 debug
  签名。`update/manifest.json` 更新为 `20261229-v221-97c1bb31`；手机 2.0.0 及以上可在
  设置中通过 Git 更新取得同一载荷。
- **可选固化包**：`A7R3A-Persist-V2.21-Optional.zip` 15,850,716 B，SHA-256
  `c1c9c781de0191cb89e55b5349e743cdc22b90503334cdfa78b6a52b40558f42`；包内
  addon `97c1bb31…` + FL4 `6b6c7564…` 已通过 2026-12-29 真冷启动，风险与默认不安装的
  定位不变。2026-12-28 的 `d89bde13…` 成功记录保留为历史。
- **验证边界**：本次真机日志只有 `SDK_ASPECT43_NOOP=0`，没有真正开启/关闭 4:3 的 `SET=1`
  记录；aspect43 的 4:3 运行时重建/3:2 回退与 JPEG 单独拍摄修复尚未单独真机复测；
  PTP RAW 实际帧读取、手机预览与 PC 传输仍无成功验收记录；手机 2.0.2 的 UI、Git 更新、
  SAF 资源写入、RAM LUT 与拍照→拉帧→显示本轮未重新真机验收；LIRO 暂停；其它 v3.4
  增量未逐项验证。

## 2026-12-29：V2.20 Release 追加 PC 可选固化包（高风险，默认不安装；V2.21 已接替）

**满足“把已实测成功的固化方案作为可选项提供”的要求；默认一键注入与手机 APK 仍为纯 RAM**

- **选择性提供**：在 V2.20 Release 追加独立的
  `A7R3A-Persist-V2.20-Optional.zip`（PC only）及校验文件。主菜单 zip、默认
  `一键注入.cmd` 和 Android APK 的二进制均未修改，也不会自动运行固化；手机 APK 不提供
  写 Flash 入口。用户必须主动下载/解压/运行 `一键固化.cmd`，并在脚本中显式确认。
- **历史实机证据**：2026-12-28 曾在本机 ILCE-7RM3A 完成固化并通过真冷启动：V2 菜单出现、
  SD `STATE.BIN=OK slot=A seq=1`、`ARMED_RC=0`、`SDK_LUT_ABI=0x2`、
  `SDK_INSTALL_COMPLETE`、`SDK_WB_READY=0x1`。**当时使用的是较早的 `d89bde13…`
  （2,265,592 B）插件**；这是历史证据，不冒充当前组合已验收。
- **当前包更新**：包内插件 pin 从 `1c1eeb23…` 更新为 V2.20 的 `426be539…`
  （2,275,400 B，含 WB_EXT / USB RAW 延迟激活 / 相册删除弹窗修复 / aspect43 修复 /
  健康标记）；FL4 `1723b6bb…`、A7R3A DMA `263e6b77…` 与 ABI 2 loader 变体
  `ffaabdd…` 保持不变。`SD_CARD` 的 `PLUGIN_A.SO` 与 `SLOT_A.MF` 已重生成
  （清单 digest 前 8 字节 `24a241740c5e422b`，`SLOT_A.MF` SHA-256
  `5ada174173325613a0d5483c50df010b6c7984016cbf3399ef33c6909af85fb8`）。
- **危险提醒**：固化会写相机内部 Flash（`/etc/A7R3PRE.SO`、`/etc/ld.so.preload`）；
  干净相机还可能需要另行明确授权，用官方接口失效 `/dev/nflasha5` 的 WBI 快照。
  写错、兼容性失败、固件不匹配或写入中断电可能导致相机无法开机/变砖，严重时需服务模式
  或维修；全量备份不能保证恢复所有故障。`一键固化.cmd` 启动时和 helper 首次确认时都明确
  显示“无法启动/变砖”警告，写 SD 与写 `/etc` 前仍需输入 `YES`。指南见
  [PERSIST-OPTIONAL.md](PERSIST-OPTIONAL.md) 与包内 `docs/ONE-CLICK-PERSIST.md`。
- **验证边界**：当前 V2.20 `426be539…` 固化组合仅通过离线测试——在真实 `SD_CARD` 母本上
  验证布局、A/B/回滚/幂等/冲突保护/健康标记/危险提示，并在独立解压目录运行 86 项离线测试
  与 `--dry-run`。**本次没有写入真实相机或 SD 卡，也没有对当前 pin 做真实冷启动验收。**
  历史成功仅覆盖 `d89bde13…`；后续检查结果仍以真机为准。
- **归档**：`A7R3A-Persist-V2.20-Optional.zip` 15,842,146 B，SHA-256
  `56025460b4fe8e91de40a806231136c9b4fb0b38215a4836e4ad6e42c30caa02`；
  不包含制作机的 `nflasha10`/WBI 备份、安装日志、测试临时目录或 `__pycache__`。
  包内包含许可/来源说明、持久化辅助源码与 loader 变体生成脚本；上游源代码可从其仓库获取。
- **专门指南**：新增 [PERSIST-GUIDE.md](PERSIST-GUIDE.md)，集中说明风险、准备、一键步骤、
  冷启动验收、WBI/双卡排查、临时停用、卸载回滚与高级参数；README、可选包说明和 Release
  都会指向它。该指南不改变任何二进制或当前真机验证边界。

## V2.20（2026-12-29，上游 v3.4 移植版正式发布；已被 V2.21 接替）

**WB 增强 / USB RAW 直出 / 原生 4:3 + JPEG 修复；配套手机 APK 2.0.1**

- **版本定位**：项目主线从 V2.10（上游 v3.3）升级为 V2.20（上游 v3.4，tag `v3.4`，
  commit `64902c8747856ae42a625230e4c238352fc3fff5`，GPL-3.0）。合入 WB_EXT、
  USB 3.0 PTP RAW、槽跟踪 DMA 与配套 PC GUI；保留 V2.10 的菜单、双曝光、圆盘快捷菜单、
  示波器与 A7R3A 兼容修改。既有 V2.10 及更早版本标签不变。
- **WB_EXT 白平衡增强**：A7R3A FL4 白平衡移植已注入，日志 `SDK_WB_READY=1`，用户此前
  确认白平衡核心测试通过。**LPF 阻尼档位尚未实现**，`wb_control` 当前返回
  `lpf_applied=0`，菜单阻尼选项暂无效。
- **USB RAW 直出**：相机端 v34-ptp1 注入实测 PASS，日志
  `SDK_PTP_RAW=READY/ON`、`BURST15_OK`、`HOOK_OK`；A7R3A 适配 DMA（CamAif vtable
  `0x646AB6B8`）确认 `armed=1`。菜单不再置灰，库未加载时可先开启（`ON_PENDING_LIBS`），
  切 PC Remote 加载两库后自动激活。手机 1.3.1 以 A7R3A PID `0x0D9B` 成功连接并读到
  `INFO`/`SLOTS armed=1`；**实际拍照→拉帧→手机预览和 PC GUI/CLI 传输尚无成功记录**。
- **aspect43 issue #1 已修复**：删除遮蔽上游的旧 `local/modules/a7r3_aspect43.c`，
  把 A7R3A v3.10 固件库核对过的偏移纳入 `tools/carry_map.json`，让上游 `e6e04c8`
  的 CanvasSizeAcsr/MprCtrlStillMgr 缓存重建与 4:3→3:2 回退逻辑真正编译；新增
  `tools/check_aspect43_fix.py` 并接入 `build.ps1`。真实相机 JPEG 单独拍摄复测仍待完成。
- **发布产物**：
  - addon `dist/addon_lut.so` 2,275,400 B，SHA-256
    `426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`。
  - WB FL4 `dist/a7r3_fl4_r3a.ko` 50,192 B，`1723b6bb…f3dbffe02e`；
    A7R3A DMA `dist/a7r3_dma.ko` 10,512 B，`263e6b77…fd65996e7d`；
    PC GUI `dist/A7R3_PTP_Raw_GUI.exe` 32,146,513 B，`d62602a7…f15973c3238`。
- **手机 APK 2.0.1**：版本码 17、同 debug 签名；唯一载荷变化是内置 addon 从
  `1c1eeb23…` 改为 `426be539…`，另有 README/版本与发布文档更新。APK
  `..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.1.apk`，1,486,030 B，SHA-256
  `29a809dfe17b226429d58c0288d1f06324c46fff4ab8ac4c2d08e004573d9966`，随 V2.20 Release
  分发。`update/manifest.json` 仍为 `20261229-aspect43-426be539`，与 2.0.1 内置一致；
  2.0.0 可在设置中检查 Git 更新获取修复，无需重装。
- **边界**：手机端 UI、Git 更新、SAF 资源写入、RAM LUT、RAW 拉帧/预览及 aspect43 修复
  均仍待真机验证；LIRO / 拍摄结果预览暂停。默认一键注入与手机 APK 仍只支持纯 RAM；
  高风险可选固化包为同一 Release 的独立附件，默认不安装，见下方补充记录。
- 发布资料：[V2.20 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.20)、
  [README](../README.md)、[PORT-V34-WIP.md](PORT-V34-WIP.md)（文件名保留历史）、
  [PTP-RAW-R3A.md](PTP-RAW-R3A.md)、[MOBILE-INJECT.md](MOBILE-INJECT.md)。

## 2026-12-29：修复原生 4:3 + JPEG 单独拍摄报“存储卡空间不足”（issue #1）

- **实际构建根因**：上游 `e6e04c8` 的 `a7r3_aspect43.c` 已在 `67b4084` 导入 `vendor`，但
  `local/modules/a7r3_aspect43.c` 的旧 A7R3A 覆盖文件一直遮蔽它；`build.ps1` 每次都把旧
  797 行版本复制到 `build/src`，因此此前 `dist/addon_lut.so` 只有旧的
  `invalidate_canvas_size_cache()`，二进制缺少 `SDK_ASPECT43_CANVAS=/STILLMGR=/REVERT=`
  标记，issue 所报问题在发布二进制中真实存在。
- **修复**：删除旧覆盖文件，让上游修复完整进入 rebase；把 A7R3A 的 libObj、libmprctrl 与
  viewUnified2 偏移加入 `tools/carry_map.json`。新增 R3A 值经 A7R3A v3.10 固件库符号/
  反汇编核对：`_Znwj` PLT `0x153a9c`、PrmLong/ParamBase ctor `0x15ca35`、
  ParamList::add PLT `0x157af0`、requestModelExecute PLT `0x155dec`、`@M00B` `0x62c8ae`；
  libmprctrl stillMgr/GOT/guard 为 `0x45a88`/`0x4348c`/`0x45c68`，函数
  `0x1b0f1`/`0x1c16d`；libBizFw 为 `0x33511`/`0x33811`。
- **构建防回归**：`build.ps1` 在符号检查后运行 `tools/check_aspect43_fix.py`，同时检查
  生成源码中的缓存重建/回退函数、R3A 偏移和最终 `.so` 的日志标记。
- **新产物**：`dist/addon_lut.so` 2,275,400 B，SHA-256
  `426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`；FL4/DMA 未变。
  `update/manifest.json` 已发布为 `20261229-aspect43-426be539`，手机 App 2.0.0 可通过
  Git 更新获取修复，无需重新安装 APK。
- **验证范围**：两次完整离线构建可复现同一 SHA-256，强未定义符号 0（弱引用 3 个可空），
  新标记和此前的 USB RAW 延迟激活、删除弹窗上键修复、健康标记均在二进制中；源码修复与
  上游 `e6e04c8` 逐行一致（仅 R3A 偏移不同）。**真实相机 JPEG 单独拍摄复测仍待完成**。

## 2026-12-29：手机 2.0.0（UI 重做 / Git 注入包更新 / 可选 LUT-WAV）

- **手机端 2.0.0（versionCode 16，同 debug 签名）**：单 Activity `AppShell` 重构为
  极简深色界面，带可折叠导航侧栏与底部 `注入 / 监视 / 传输 / 设置` 四页；原主页的长说明、
  旧 credits 卡片与 RAW 跳转按钮已移除，上游、许可、许可全文及 APK 签名证书统一到
  `设置 → 关于与许可`。APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.0.apk`，
  1,481,934 B，SHA-256
  `d1bda4f6c42994d528a9bfe6e70b62704bd35239a5cdc32d966c18c1144033c4`。
- **Git 注入包更新**：新增本仓库 `update/manifest.json`（首个
  `update_id=20261229-5015277`）与生成器 `tools/update_manifest.py`。App 只从固定的
  GitHub raw → jsDelivr 地址读取，更新 `dist/addon_lut.so`、`dist/a7r3_fl4_r3a.ko` 与
  `prebuilt/a7r3_dma.ko`；loader `a7r3_ramload` 不参与更新。下载执行大小、SHA-256、
  ARM ELF 类型校验后原子启用，失败回退内置。协议与信任边界见 `update/README.md`。
- **可选资源**：App 内置 6 个 ZVLOOK01 LUT 包和 7 个 24 kHz 单声道 16-bit WAV（来源与
  CC 许可见 `assets/licenses/` 与 App 关于页）；不在随包资源中加入版权不明的梗音。
  资源页可选一个 LUT 上传为 `/tmp_bt/a7r3_looks.bin`，由 V2 addon 启动时按 RAM 包加载；
  其余 LUT/WAV 经 Android SAF 写入用户选择的相机 SD 的 `LUT\` 与 `SHUTTER_SFX\`，
  可在一键注入前自动同步。Service Mode 不挂载 SD，WAV 无 RAM 路径。
- **RAW 监视/传输**：`RawActivity` 被共享的 `RawModuleView` 取代，监视与传输同在单
  Activity 中保留会话；预览、存盘、drain 与文件列表逻辑延续。真机 UI、Git 更新、SAF
  写入、RAM LUT 加载、RAW 拉帧与预览均待复测。离线 APK/资源/签名/清单校验通过。
- 本次不修改 `dist/addon_lut.so`、FL4、DMA 字节；2.0.0 内置与 manifest 均对应现有
  `1c1eeb23…`/`1723b6bb…`/`263e6b77…` 载荷。

## 2026-12-28～29：USB RAW 复活/延迟激活 + 手机 1.3.5 + 删除弹窗修复（历史构建）

- **撤销临时置灰**：当天的 `A7R3_PTP_RAW_UI_GRAYED` 临时停用改动已撤销，`USB RAW直出`
  恢复可用，不再强制置灰或拒绝 `a7r3_ptp_raw_set_enabled(1)`；旧 `CONFIG.CFG` 可正常恢复。
  随后的延迟激活修改进一步取消了显示就绪态对菜单的限制。
- **USB RAW 不再因库未加载而置灰（延迟激活）**：`a7r3_ptp_raw_set_enabled(1)` 在两库未加载时
  先记录 `SDK_PTP_RAW=ON_PENDING_LIBS`；`a7r3_ptp_raw_tick()` 每 500ms 检查，两库出现后自动
  加载 DMA 并安装 burst/hooks（`SDK_PTP_RAW=LIBS_READY`、`ON`、`HOOK_OK`）。`a7r3_config.c`
  的 `ptp_raw` 项去掉就绪谓词，`CONFIG.CFG` 的 `ptp_raw=1` 可在启动时恢复为待激活状态，
  切到 PC Remote 后自动生效。
- **相册删除确认弹窗修复**：`a7r3_pb_wave.c` 的 `pb_wave_key_cb()` 在焦点模块报告原生弹窗
  抑制时不再截获上键去打开示波器页，而是把上键交给确认弹窗；`a7r3_pb_wave_tick()` 同时隐藏
  波形与清晰度评分。修复删除照片确认时第一次上键先显示波形、焦点和评分的问题。
- **固化适配标记**：`local/a7r3a_entry.c` 在原生菜单安装成功分支追加
  `SDK_INSTALL_COMPLETE`，供 A7R3A 持久化 loader 的健康门识别；纯 RAM 注入行为不变。
- `dist/addon_lut.so` 更新为含延迟激活与相册删除弹窗修复的候选（2,267,608 B，SHA-256
  `1c1eeb23e3aa2ac9e335b6ba242c7d9dfa2c04ceab695b31a0c0666be3fdfb3a`，含健康标记）；
  `dist/a7r3_fl4_r3a.ko` 保持 WB WIP 候选；`dist/SHA256SUMS.txt`、`dist/README.md` 同更。
- **手机端 1.3.5（同 debug 签名）**：内置 `1c1eeb23…` addon；`RawActivity` 含最新 RAW 帧的
  手机本地 ARW2 预览（1600×1064）和“实时监看最新帧”模式（只拉最新槽、不逐帧存盘）。
  APK `A7R3A-Injector-Mobile-1.3.5.apk` 1,189,483 B，SHA-256
  `f498f3ee461ce52b97beb84b3e64c06b9cf08d1deac106caa4bf95830a46643a`。解码与手机预览链路
  已离线验证（详见 `..\A7R3A-OTG-Injector\docs\USB-RAW-1.3.5.md`）；真机拍照→拉帧→预览、
  延迟激活与删除弹窗修复仍待复测。
- 已实机确认（外部 A7R3A 固化适配）：真冷启动后 V2 菜单出现、`ARMED_RC=0`、
  `SDK_LUT_ABI=0x2`、`SDK_INSTALL_COMPLETE`、`SDK_WB_READY=0x1`，日志
  `SDK_PTP_RAW=NOT_READY`；该项当时未启用，PTP RAW 实际拉帧仍待实测。

## 上游 v3.4 移植过程（2026-12-28，历史记录）

- 当时正在 `main` 上同步上游 v3.4（WB 增强 / USB 3.0 PTP RAW 直出 /
  原生 4:3 修复等）并适配 A7R3A；当轮属于开发中状态，尚未发布。
- A7R3A 已完成：WB 核心（用户实测通过，日志 `SDK_WB_READY=1`）；PTP RAW 相机端
  注入（`SDK_PTP_RAW=ON`、`BURST15_OK`、`HOOK_OK`，A7R3A CamAif 补丁 DMA
  `armed=1`）；手机 APK 1.3.1 以 A7R3A PID `0x0D9B` 真机连接成功、读到
  `INFO`/`SLOTS armed=1`。
- 手机 APK 1.3.2（同 debug 签名、versionCode 12，`A7R3A-Injector-Mobile-1.3.2.apk`，
  SHA-256 `b8e58f96b90417057b0ccf63af27fcb3878a65d66b7abd399e00771cf7a0c311`）
  已加入无帧 pull 保护与 RESP 后 25ms 命令间隔，**待用户真机复测拍照→拉帧**。
- 暂未完善：WB LPF 阻尼（选项无效果）；PTP RAW 实际拉帧/PC 客户端实测；
  手机端仅保存 cRAW `.bin`，未封装 ARW/DNG；LIRO/拍摄结果预览暂停；
  上游 v3.4 其它 A7R3A 变更未逐项验证；`dist` 正式 addon/FL4 仍为 V2.10 旧产物。
- 后续已完成并正式发布为 V2.20，见顶部条目。移植状态与验证边界：
  [PORT-V34-WIP.md](PORT-V34-WIP.md)、
  [PTP-RAW-R3A.md](PTP-RAW-R3A.md)、[MOBILE-INJECT.md](MOBILE-INJECT.md)。

## LUT 选择器修复与手机端 1.2.1（2026-12-25，主分支热修复）

- 源码提交 `872fa7511c09ef4bd79f9e0503fcbc5f04e91f77`：修复 V2.10 在 A7R3A 上
  切换 LUT 包后插件 LUT 列表仍按初始长度显示的问题。恢复 V1.80 在弹窗打开前
  同步 `NODE_LUT_PACK->count` / `NODE_LUT_SEL->count` 的实现；切换包后列表即时
  刷新，不再出现“未找到LUT”空槽，也不会因选择失效的旧槽而触发重扫、退回默认包。
- 从“切换 LUT 包”选项表移除末尾合成的“刷新LUT包”空值项；无 LUT 时不再额外
  暴露“未找到LUT(点此重扫)”占位项。独立的“刷新SD卡LUT包”菜单项保留。
- 手机端：**A7R3A Injector Mobile 1.2.1**（`com.a7r3a.otg`，versionCode 9），
  APK `A7R3A-Injector-Mobile-1.2.1.apk`（1,009,187 B，SHA-256
  `085c65dda80415af0a26ae0dba8f9d4e5566c206bff29a660f60c1fb2218fbcf`）内置
  修复版 `addon_lut.so`（1,865,200 B，SHA-256
  `bb20713737e405889226ba123e6afe384b5d3d1ba94ffc42440cd48fe950f2be`）、原 FL4
  内核模块与 loader；使用同一 debug 签名证书，可直接覆盖安装 1.2.0。
- 已由用户在 ILCE-7RM3A fw 1.00 上通过纯 RAM 注入实机确认：LUT 包切换、LUT 列表
  刷新与选择 LUT 均正常。V2.10 标签及其原始产物保持不变。

## V2.10（2026-12-24，上游 v3.3 移植版）

**移植上游 v3.3 相机端功能，并修复 A7R3A 上的浮窗/菜单兼容问题**

- 核心菜单与功能上游由 `v3.2-5-g1e1b18d` 升级到 `v3.3`（tag `v3.3`，commit
  `8edba593eebd1e2dd37880c0605f53574af8b410`，2026-12-23，GPL-3.0）。完整移植
  与验证记录见 [PORT-V33.md](PORT-V33.md)。
- 新增/合入的相机端能力：机内 JPEG 双重曝光、圆盘快捷菜单、包围对焦侧栏、
  音频电平条避让、实时取景示波器 V2 等。本轮实机确认了菜单设置、圆盘菜单与
  波形浮窗的主要路径；双重曝光实际拍摄、包围对焦侧栏、音频条避让、AI bridge、
  DISP/双显 V2 等未逐项复核。
- 圆盘菜单快捷键新增“长按多选择器中央”（按键码 `0x70F8`）。因 5 向摇杆按住
  中央时不能同时输出方向，该模式改为：长按呼出 → 松开中央保持轮盘 → 推摇杆
  选择 → 松开摇杆执行；未推方向时短按中央关闭。Fn/MENU/C1~C4 原逻辑不变，
  控制轮选择保留。
- A7R3A 兼容修复：
  - v3.3 的 VDF pre-flip 通用浮窗路径造成进出菜单整机卡顿；通用浮窗回退到
    V2.03 的 present-hook 三面绘制路径，VDF pre-flip 仅保留给 ghost/panel/toast。
  - 菜单/侧栏关闭后波形浮窗延迟 400ms 重建底图，修复呼出轮盘时波形窗出现
    旧菜单残留。
  - `a7r3_disp_state` 的直方图位置重试限制为 4 次，失败后记录
    `SDK_HIST_NO_MATCH` 并停止；A7R3A 上该移位增强未启用。
- 上游 v3.3 新增的圆盘快捷菜单与包围对焦字模改用 OFL 思源黑体重新生成，
  不再使用微软雅黑；新增 `tools/gen_radial_menu_font.py` 与
  `tools/gen_fb_view_font.py`。
- 手机端：更名为 **A7R3A Injector Mobile**，版本 1.2.0（versionCode 8，包名
  `com.a7r3a.otg`），APK `A7R3A-Injector-Mobile-1.2.0.apk`；内置本版
  `addon_lut.so`、FL4 内核模块与 loader。
- 产物：`addon_lut.so` 1,864,996 B，SHA-256
  `fa48f32c95f0c178217257794f0f19d61a2d321f28389e32b20babc9c43e2364`；
  `a7r3_fl4_r3a.ko` 未变（45,128 B，
  `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888`）。
- 固化/Flash 风险：本版不导入、不编译、不打包上游 v3.3 的 persistent-entry /
  Flash 安装器。该上游路线会写 `/etc/A7R3PRE.SO`、`/etc/ld.so.preload` 并清零
  `/dev/nflasha5` 前 64 字节；它面向 A7R3 v3.10，A7R3A 未经验证，写坏启动链
  可能导致相机无法开机/变砖。请只使用纯 RAM 注入。

## V2.03（2026-12-20，修复版）

**SD LUT 包列表在插件初始化时完成扫描**

- 手机端在 V2.02 上仍只显示一个 LUT 包；PC 诊断实测同相机双卡环境能枚举到
  12 个包（两张卡各 6 个），确认枚举分支修复本身有效。
- V2.03 在 `a7r3_lut_install()` 的初始 RAM 包加载后立即调用
  `try_load_bundle_internal(1)`，让原生“切换 LUT 包”列表在插件初始化时就填入
  全部 SD 包；首次打开即可看到全部包，手动刷新仍有效。
- 保留 V2.01/V2.02 的 2112 字节 find-info 与 FSYS PrFILE2 修复；内核模块未变。
- PC 工具：`test.ps1` 恢复 UTF-8 BOM（V2.00 起丢失），Windows PowerShell 5.1
  下可正常解析中文，一键注入流程未变。
- 产物：`addon_lut.so` 1,282,000 B，SHA-256
  `60f8d55671974da9d90ba2776b3530a464162b6dbd3d54752e0f946c81d3268f`；
  `a7r3_fl4_r3a.ko` 未变（45,128 B，
  `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888`）。

## V2.02（2026-12-20，修复版）

**修复 exFAT 卡只列出一个 LUT 包**

- V2.01 的 `g_find_info[2112]` 只作用于 FSYS PrFILE2 分支。V2.00 上游 v3.2
  的 `acquire_drive()` 读取 `drv+0x920`，把 exFAT 判为 `fs_type=0x10` 并进入
  TNTFS 直读分支；该分支在这台相机上仍只枚举到第一个 LUT 包。
- V2.02 恢复 V1.80 已验证的做法：LUT 扫卡固定使用 FSYS PrFILE2 分支
  （`*out_fs_type = 0`），同时保留 V2.01 的 2112 字节 find-info 修复。
- 刷新后“切换 LUT 包”会列出 exFAT 卡上的全部包。上游 v3.2 仍是逐包加载，
  V1.80 的“全部”合并目录未在本版恢复。
- 产物：`addon_lut.so` 1,281,984 B，SHA-256
  `97987c854177b0095bb886b5614b4ad7609f59f5b8f66b416d12e20db307da74`；
  `a7r3_fl4_r3a.ko` 未变（45,128 B，
  `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888`）。

## V2.01（2026-12-20，修复版）

**修复 FAT 格式 SD 卡只枚举第一个 LUT 包的问题**

- 根因：V2.00 上游 v3.2 移植把 `build/src/modules/a7r3_lut.c` 的 PrFILE2
  find-info 缓冲区从 V1.80 使用的 2112 字节改成 128 字节，`fsnext()` 无法继续
  枚举；刷新 SD 卡 LUT 包时只能发现第一个 `.bin`。
- 修复：`tools/port_patches_latest.py` 增加回归补丁，恢复
  `g_find_info[2112]`，并重新构建 `addon_lut.so`。内核模块未变。
- 刷新后“切换 LUT 包”会列出全部扫描到的包。上游 v3.2 的 LUT 菜单为逐包加载，
  V1.80 的“全部”合并目录未在本版恢复；README/LUT-PACKS 已按实际行为修正。
- 产物：`addon_lut.so` 1,281,988 B，SHA-256
  `81a831e8ebb99914524302cd609af1eb98aa2d4403ae40c75d630350b79705be`；
  `a7r3_fl4_r3a.ko` 未变（45,128 B，
  `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888`）。

## V2.00（2026-12-19，正式版）

**上游 v3.2 原生 Tab7 菜单（4 主页 + 7 二级菜单）+ 新 FL4 内核 ABI；实机验收通过**

**两个上游项目（完整署名与来源见 [NOTICE.md](../NOTICE.md)）**

- 核心菜单/功能上游：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)，
  `v3.2-5-g1e1b18d`（commit `1e1b18d3556dff0d730a133c505e3ec34f4ec63d`），GPL-3.0。
- A7R3A 移植上游：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)，
  `V1.80`（commit `f026721553eaf3b7159a0389c43afd885fa220d2`），GPL-3.0。

**主要变更**

- 菜单树、触摸、相册/实时取景、LUT 用户态与实时浮窗换到上游 v3.2；新 LUT 支持
  多影调模式/PP 叠加，并修复 LUT 设置页过期菜单指针崩溃。
- 新增/启用真实 FL4 内核模块：原生 4:3（SA aspect/BaseCrop/BackupRead 虚拟化）、
  视频增强/H.265（4K30/25p、1080p60/50p）、扩展长曝、LUT FD_BANK (0x7E65)、
  BULB14、STAPLE；用户态边界、运行时符号解析和 4:3/视频模块补全。
- 恢复 `CONFIG.CFG` 加载/自动保存/手动保存；移除配置跳过与测试门控。
- 曝光补偿波轮：“屏蔽物理曝光波轮”和“长按按键调 EV”解耦，长按项可直接选。
- 修复单卡 LUT 扫卡死锁；启动不自动扫 SD，菜单“刷新 SD 卡 LUT 包”时扫描合并。
- 修复覆盖层黑像素/残留、伪色透明尺寸、原生绘制覆盖造成的彩色物体花屏，
  并去掉高频诊断日志，改善示波器/菜单延迟；实时取景改用原生绘制后重绘。
- 开源合规：中文字模改为 OFL-1.1 Source Han Sans SC 重新生成；补齐两个上游、
  GPL-3.0、第三方 LUT/字体/驱动与无固件分发说明。
- `build_zig.ps1` 提供无需 ARM GCC 的内核模块可复现构建。

**最终产物**

- `addon_lut.so`：1,281,864 B，SHA-256
  `f55a0dde9423ae89fabf51e9442e684564a50beaaf62500d508690d66c3a8331`
- `a7r3_fl4_r3a.ko`：45,128 B，SHA-256
  `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888`
- 最终构建已在 ILCE-7RM3A fw 1.00 上实机验收；启动加载既有配置
  （`SDK_CFG_LOAD=0x39`），新内核加载 5/5 hook。

逐项状态、偏移依据和验证记录见 [PORT-V200.md](PORT-V200.md)。

## V1.80（2026-12-13）

**新增：相册显示增强（移植上游 v3.10 `a7r3_pb_wave`）**

- 第 1 页第 3 行由「回放对焦」改成二级菜单 **「相册显示增强」**，内含两项：
  **相册显示焦点位置**（关/小/大，原功能搬进来）+ **相册显示波形图**（关/绿色/白色）。
- 波形：在相册**信息页**（DISP 第一页）上半屏空白处叠加 **256×128 二维亮度波形**，
  横轴=照片列、纵轴=亮度，翻页自动刷新；连拍组封面 / 直方图页 / 无 UI / 菜单 / Fn
  界面一律自动撤掉。
- 数据源：只读映射 `/dev/mem` 的回放平面（UYVY 1920×1080、行距 3840、Y 在奇数字节），
  靠 VPH 块 `+0x500/+0x520`（竖拍优先 `+0x200`）判断当前显示的缓冲；画面宽度优先用
  回放回调给的真实像素尺寸（3:2/16:9/4:3/APS-C/竖拍），取不到才退回内容判断。

**新增基建：帧缓冲持久叠加层**（`local/core/a7r3_fb.c`，上游 174 行）

- `a7r3_fb_overlay_set/hide/pump`：工作线程暂存位图，present ioctl 钩子里应用；
  只写"透明(0) 或本来就属于我们"的像素，原生 UI 画过的地方**一个都不碰**；
  隐藏时也只清自己的像素，不回写旧快照（避免把弹窗/翻页的像素盖回去）。

**偏移** — 本功能**不新增任何库偏移**：只用硬编码物理地址 + 只读映射。
首次上机需确认两处物理地址在本机有效（回放环 `0x3A800000` 起 4 MB、VPH 描述符页
`0xF3441000`）；失效时表现是"波形不显示"，**不会崩**（`pb_buf_from_block` 全部返回
NULL → 一直 `wave_hide`）。

**顺带** — `port_patches.py` 新增 5 条补丁：`pb_focus` 暴露 `a7r3_pb_focus_main_info()`
并把 burst-cover 通知转发给波形；`dual_hud` 的 `GetLayoutMode` 钩子转发 DISP 页号。
`STRICT` 增到 13 条。

**产物** — `addon_lut.so` **710,608 B**（`5e84346d…82e1fd`）、`addon_release.so`
**529,328 B**（`23906315…11b94`，不含本模块 → 该行显示未就绪）、`addon_core.so`
532,076 B；强未定义 0。内核模块未改（22,836 B / `e_flags 0x05000200`）。

**工具链（一键注入）** — 不再要求手动 Zadig：`host/win_usb_driver.py` 新增 `auto-bind`，
用随包的 **libusb-win32 1.2.7.3**（Zadig 2.8 同款，`host/win_driver/drv/` 里）绑 MSC 节点，
注入结束由 `test.ps1` 的 `Restore-DriverIfBound` 删包还原原生 `USBSTOR`；
绑定后用 pyusb 真开一次设备，拦下 libwdi 1.5.1（1.4.0）那种“装得上、打不开”。
Service Mode（0336）仍由 wdi-simple 补绑。首次使用若签名证书未登记，按提示用 Zadig 绑一次即可。

---

## V1.77（2026-12-13，本地累计版，未推送）

**新增：第 2 页「5GHz WiFi」六档**（移植上游 v3.10 `a7r3_wifi5g.c`）

- 关闭 / 自动 / 信道 36 / 44 / 149 / 161；改完**重开 Wi-Fi 传输**生效，免重启、免写盘。
- 实现方式照上游：拦 Wi-Fi 栈自己调用的 `Backup_*` GOT 槽，把 NVRAM 回读虚拟化成
  5GHz 所需的值；再把 `libNetService.so` 里三处频段立即数从 `0x01`（2.4G）改 `0x02`
  （5G）。关闭时三处立即数复位、GOT 槽全部还原。
- 未做持久化：重启/重新注入后回到「关闭」（等 `config` 模块统一做 `CONFIG.CFG`）。

**偏移（全部按 R3A 重解，新增进 `tools/resolve_table.py`）**

| 库 | 项 | R3 | R3A | 结论 |
|---|---|---|---|---|
| libbackup.so | `Backup_read/read_4Byte/write/nread` | `0x1205/0x1235/0x1359/0x169d` | 同 R3 | 该库与 R3 一致 |
| libWlanResource.so | `Backup_read(_4Byte)` GOT | `0x8210/0x8384` | 同 R3 | |
| libInfraNfc.so | `Backup_nread` GOT | `0xe360` | 同 R3 | |
| **libNetService.so** | `Backup_read` GOT | `0xa7228` | **`0xa7288`** | **按符号重解，不能抄 R3** |
| **libNetService.so** | `Backup_write` GOT | `0xa7fb0` | **`0xa8010`** | **同上** |
| libNetService.so | 4 处 `.text` 位点 | — | `0x5da10 / 0x5dc70 / 0x5dcc2 / 0x5dcd2` | 逐字节命中（新增 `kind="bytes"`，`BYTES_OK`） |

**失败闭环** — `install()` 先核对：5 个 GOT 槽可写、4 个 `Backup_*` 可读、anchor
`d3 4a 00 23` 与三处 `01 2x` 立即数逐字节匹配。任一不符 → `ready=0`，菜单行标题照常但
说明行显示「Wi-Fi 模块未就绪」，且**一个字节都不写**。

**产物** — `addon_lut.so` **677,940 B**（`8ccdd657…32179e`）、`addon_release.so`
**516,204 B**（`111d1a40…dd4454`，Release 不含本模块 → 该行显示未就绪）、
`addon_core.so` 518,952 B；强未定义 0。内核模块未改。

---

## V1.76（2026-12-13，本地累计版，未推送）

**去掉「Fn 触摸：已装载/未装载」状态行**

- 第 2 页由 5 行回到 **4 行**：快门音效设置（子菜单）/ STAPLE 增强 / 恢复全部默认 / 插件版本。
  Fn 触摸在 V1.74 已经验收通过，这一行不再需要常驻菜单。
- 「插件版本」状态行同步瘦身为 `内核 ABI x · 菜单触摸开/关`（去掉 Fn 触摸段）。
- 释放 id：procid `0x7f20`、合成串 `0x7f010174`；`PROC_ID_EXT_MAX` 回到 `0x7f1f`。
- **功能本身不变**：Fn 2×6 点选与 A5 上半屏后拨轮都还在，`a7r3_menu_touch_fn_hooked()`
  与 `SDK_FNTOUCH_*` 诊断日志继续保留（排查时仍可用）。
- 产物：三个 `.so` 全部重建（强未定义 0）—— `addon_lut.so` **657,292 B**
  （`9efb293d…7c5d9e`）、`addon_release.so` **510,516 B**（`40fdd880…0eeebb`）、
  `addon_core.so` 513,276 B；内核模块未改（22,836 B / `e_flags 0x05000200`）。

---

## V1.75（2026-12-13，本地累计版，未推送）

**新增：A5 上半屏滑动 = 后拨轮**（移植上游 v3.10 `84d19d1` 的 `gesture.c` 增量）

- 本仓 `vendor/` 基线是 `f3254f5`，早于该提交，所以这段状态机一直是缺的；而
  `a7r3_menu_touch_fn_dial_step()`（V1.72）与 `fn_belt_open()`（V1.74 语义已改为
  「上层面板已打开」）早已实现，缺的只是调用者。
- 触发：Fn 视图有效 + `+0x360 == 2/3` + 落点 `y < 304` + 单指 + 单步 ≥46px +
  冷却 ≥55ms → `fn_dial_step(±1)`；刻度型项（曝光/闪光补偿）方向自动取反。
- 抬指后若已步进过会吞掉该 tap，避免「滑完又点一次」。

**新增日志** — `SDK_GES_FNSTEP=<累计步数>`，每次成功步进一条。

**构建硬化（fail-closed）** — `tools/port_patches.py` 新增 `STRICT` 门：本次移植的
7 个必需标记缺一即返回 2；再加 2 条唯一性断言（同一段补丁被重复应用也返回 2），
`build.ps1` 检查退出码后直接终止。此前补丁锚点失配只会
`!! pattern not found` 然后继续编译，产出一个「能注入、功能静默失效」的 `.so`。

**验证** — 移植后的 `build/src/modules/a7r3_gesture.c` 与上游 `2deb2b4` 逐行比对：
上游行一条不缺，仅多 9 行（2 段注释 + `g_fn_steps` 计数 + 日志）。

**产物** — `addon_lut.so` **658,860 B**（`6c0cf5d4…f3007d`）、`addon_release.so`
**512,096 B**（`374c6f00…1e0744`）、`addon_core.so` 514,840 B（**未变**：Core 不含
gesture，反证改动只落在 gesture 上）；三者强未定义 0。内核模块未改
（`e_flags 0x05000200`、`.bss 330,496 B`、22,836 B）。

---

## V1.74（2026-12-13，本地累计版，未推送）

**修复：Fn 选择栏在屏上却点不动**

实机日志（`test.ps1 -Log`）把范围缩到一处：

```
SDK_FNTOUCH_HOOKED=1   VIEW=0x2808da60   STATE=2   VALID=1
SDK_FNTOUCH_SUB=0x0 / 0x1        ← 从来没有 2/3
```

- 点击分支的闸门原来用 `fn_belt_open()`，它要求对象 `+0x360` 为 `2` 或 `3`。
  但本机 `+0x360 = 1` 才是「选择栏显示中」，`2` 是「上层面板已打开」——
  原生 select 体 `0x1942C6` 在打开上层面板后自己把它写成 `1`，所以那个闸门永远为假，
  每一次点击都被漏掉（`SDK_FNTOUCH_TAP` 一次都没出现，而 `SDK_MTOUCH_TAPS` 正常增长）。
- 改为 `fn_view_valid()`（vptr + `state==2`），与上游 tap 路径完全一致。
  `fn_belt_open()` 保留给 A5 的后拨轮，语义注释改成「上层面板已打开」。

**版本行改为标题可见** —— 实测 exec 行不渲染高亮说明行，所以：

- 第 2 页第 4 行仍是「插件版本 V1.74」（标题）；
- 新增第 5 行 **「Fn 触摸：已装载 / 未装载」**，标题每次渲染现拼，不依赖高亮。

**日志** — `SDK_FNTOUCH_NO_VU4` 只打一次（原来每 250 ms 探测都会打）。

**产物** — `addon_lut.so` / `addon_release.so` / `addon_core.so` 全部重建（强未定义 0）；
内核模块未改（仍 V1.71.2 / 22,836 B）。

---

## V1.73（2026-12-12，本地累计版，未推送）

**新增：菜单里显示插件版本号（第 7 大类 → 第 2 页，第 4 行）**

- 行标题固定显示版本号（本例 **V1.73**）；高亮时的说明行显示运行状态：
  `内核 ABI x · Fn 触摸已装载/未装载 · 菜单触摸开/关`。
- 只读：按下去只在日志留一条 `SDK_TAB7_EXEC=0x7f1f`，不改任何设置（style 4 扩展项走
  `mgr_exec_hook` 的 `default: return 1`）。
- 实现：新合成串 `STR_SYN_VER_T/G = 0x7f010172/173`（避开 LUT 行块 0x100..0x140）、
  新 proc `PROC_ID_EXT_VERSION = 0x7f1f`（`PROC_ID_EXT_MAX` 同步）、
  `DECL_EXEC_ITEM(g_p2_ver, …)`、`g_p2_nodes[4]` / `g_p2_ptrs[4]`、页节点子数 3→4；
  `lookup_synthetic_utf8` 用两个静态缓冲每次重新拼串，版本号来自 `A7R3A_BUILD_VERSION`。

**新增：Fn 触摸诊断日志**（每秒一次；只有"尚未 hook"或"Fn 视图存在"时才输出）

| 日志 | 含义 |
|---|---|
| `SDK_FNTOUCH_VIEW` | Fn 视图指针（一直为 0 ⇒ 事件钩子一次都没进过） |
| `SDK_FNTOUCH_STATE` | 对象 `+0x04` 状态（必须 `=2` 才被认作 Fn 视图） |
| `SDK_FNTOUCH_SUB` | 对象 `+0x360` 子状态（必须 `=2/3` 才接管点选） |
| `SDK_FNTOUCH_VALID` | 综合判定 |

**产物** — `addon_lut.so` / `addon_release.so` / `addon_core.so` 全部重建（强未定义 0）；
内核模块未改（仍 V1.71.2 / 22,836 B）。

---

## V1.72（2026-12-12，本地累计版，未推送）

**新增：取景页 Fn 菜单 2×6 触摸点选**

移植上游 v3.10 `84d19d1`（`src/modules/a7r3_menu_touch.c` +356 行），偏移全部按本机 ELF 重解：

- 取景按 Fn 后，上半屏 12 格（2 行 × 6 列）可直接点选；点中即"选中并收起"；
  点空格（`item_id = -0xe1`）不动作。
- 与菜单触摸共用「菜单触摸控制」总开关：关掉后 Fn 触摸一起失效。
- 设置菜单（7 大类直达 / 左右翻页 / 行项点选 / 二级弹窗 / 右下角返回）**逻辑一行未改**：
  只在"原生设置菜单不是当前视图"时接管点击，点完立刻 `drain_taps()`，不会一次点击走两行。

**偏移解析（16 条，全部 PASS/STRUCT_OK，无 CARRIED）**

| 组 | 值 |
|---|---|
| `VU4_VIEW_FN_VPTR` | `0x00294120`（RTTI 名称 `10ViewFnMenu`，构造器 `0x18B2FC` 交叉验证） |
| 4 个槽 | `0x294140` / `0x294144` / `0x29420C` / `0x294218`（相对重定位 + in-RX + vtable-run + `word[slot] == REAL`） |
| 4 个 REAL | `0x1895F1` / `0x18966D` / `0x18FB61` / `0x19447B`（ACT/EV 还要求带 `TBH` 分派） |
| 4 个匿名函数 | `CHECKER1 0x18BD13` / `UNHLT 0x18BEF5` / `OPEN_UPP 0x192091` / `UPD_ARW 0x18CCF5`（in-RX + Thumb 位 + 同 TU 内确有 BL 调用者） |
| vu2 belt 三个 | `0x554F87` / `0x554FAD` / `0x55569D`（dynsym 精确） |

`tools/resolve_table.py` 为此新增了 `vptr` 与 `code` 两类断言，并把 `vslot` 扩展为
"槽值必须等于给定 REAL"；`gen_header.py` / `include/a7r3a_offsets.h` 增加 `vu4` 分组。

**对象布局**（用原生代码而不是探针确认）——`+0x298` 起 2×6 项表、项距 8 字节、空位 `-0xe1`、
`+0x360` 子状态、`+0x14C` 当前格、`+0x1C4` belt id、`+0x1F1/1F2/1F3` 标志、`+0x130` 管理器、
`+0x148` belt：原生 select 体 `0x1942C6` 用的是同一组偏移，与 R3 同构。

**产物** — `addon_lut.so` **652,348 B**、`addon_release.so` **505,592 B**（两者都含 Fn 触摸）、
`addon_core.so` 509,860 B（回归构建，不随包）；`a7r3_fl4_r3a.ko` 本轮未改（仍 22,836 B）。

**新增日志** — `SDK_FNTOUCH_HOOK` / `_NO_VU4` / `_MISMATCH` / `_TAP` / `_RES` / `_HOOKED` / `_HITS` / `_REMOVED`。

---

## V1.71.2（2026-12-12，本地累计版，未推送）

**修复：强度 >100% 把绝对 look"推出去"了**

V1.71.1 让 110%..200% 真正生效后暴露出来的语义问题：`blend` 是"look 相对原厂的偏移倍率"，
而随包 `.bin`（ZVLOOK01）的矩阵是**绝对**渲染目标，`2M − I` 已经不是那个 look：
`Acros` 在 200% 把红 `(900,200,150)` 渲染成 `(0,605,655)`（出现青绿偏色），
普通胶片 look 因为"去饱和 + 抬黑位"被乘 2，观感是**发灰**而不是风格更浓。
`.zplook`（ZPLOOK01）的矩阵是**差值**，放大差值才是有定义的语义。

**改动（只改内核模块）**

| look 类型 | 矩阵 | 网格 / 色调曲线 / coef |
|---|---|---|
| `.bin` 绝对 look | 锁在 100%（作者原样，不再外推） | 软膝后的系数 |
| `.zplook` 相对 look | 整段差值按强度放大（150% = 1.5×，200% = 2×），钳进 ±4096 | 软膝后的系数 |

软膝 = `1024 + (blend − 1024) × 3/8`：200% 从 2× 降到 1.375×。
`addon_lut.so` **未改动**（SHA 与 V1.71.1 相同），可以只换 `.ko`。

**离线模型实测（60 个 `.bin` + 78 个 `.zplook`，200% 对比 V1.71.1）**

| 指标 | `.bin` 旧 → 新 | `.zplook` 旧 → 新 |
|---|---|---|
| 黑位抬升（中位 / 最大） | +7 / +240 → **+3 / +90** | +10 / +135 → **+4 / +51** |
| 7-bit 网格裁切（中位 / 最大） | 5 / 235 → **0 / 103** | 70 / 279 → **14 / 102** |
| 矩阵彩度变化 | −43%..+19% → **0%（锁定）** | 保持差值外推，最差 −29% |

**产物** — `a7r3_fl4_r3a.ko` 22,836 B（`.bss` 仍 330,496 B）、`a7r3_fl4_r3a_probe.ko` 20,912 B；
`dist/SHA256SUMS.txt` 重算。

**已知取舍** — 绝对 look 里没有 3D 网格的 7 个（`Acros`/`VV2`/`FL`/`IN`/`SH`/`FL2`/`FL3`）在 >100% 时
只剩色调曲线的轻微变化；其余 53 个靠网格差值体现增量。

---

## V1.71.1（2026-12-12，本地累计版，未推送）

**修复：LUT 强度 200% 之前"能调但看不出变化"**

三处根因同时存在，缺一条都过不了验收：

1. **菜单标签越界读（用户态）** — `local/modules/a7r3_native_tab7.c` 的 `lut_str_labels` 只写了 10 条，
   而范围检查与选项表都是 20 条。`.rodata` 里紧跟 `lut_lvl_labels[13]`，所以 10%…100% 之后
   读出的其实是 `-6…+3`。改为 20 条 `10%..200%`，描述文案同步为 `(10%-200%)`。
2. **内核网格缓存每 bank 只有 10 档** — `kmod/fl4/fl4.c` 的 `GridRow[10][405]`。ABI v2 后强度是 1..20，
   第 11..20 档会写进另一个 bank 或直接写出数组外，网格型 look 因此"看不清变化"。
   改为 `GridRow[A7R3_LUT_STRENGTH_MAX][405]`，加 `_Static_assert` 锁住槽数，
   `publish()` 再夹一次 `strength`（坏包也不能越界）。
3. **用户态把强度索引夹到 9（=100%）** — `local/modules/a7r3_lut.c` 的 `current_adjust()` 里
   `else if (ti > 9) ti = 9;`，导致 110%..200% 实际都按 100% 下发。改为按 `lut_strength_max()` 夹取。

**产物（实测）**

| 文件 | 大小 | 备注 |
|---|---|---|
| `a7r3_fl4_r3a.ko` | 22,532 B | `.bss` 330,496 B（+32,400 = 2×20×405×4），强未定义 0 |
| `a7r3_fl4_r3a_probe.ko` | 20,608 B | 只读探针同步重建 |
| `addon_lut.so` | 635,864 B | 强未定义 0；`.rodata` 内含 20 条标签指针与 `(10%-200%)` |

**其它** — `dist/SHA256SUMS.txt` 重算；`docs/ACCEPTANCE-V150.md` 的 200% FAQ 改为真实根因；
网格型 look 的 200% 视觉增量小于纯矩阵型（`scale_s7` 的 7-bit ±64 钳位是硬件边界，不是 bug）。
本轮只做本地提交，未推送远端。

---

## V1.71（2026-12-09）STAPLE 追踪 AF + 菜单三页 + 驱动政策调整

**新增：STAPLE 增强（第 2 页）**
- 把主体跟踪从固件的 Bayes Tracker 换成 STAPLE（纯内存补丁，10 处代码 + 16 B 钩子（与上游同构））。
- 人像与动物两条路径都切换；实机计数 `human / animal` 可查（`STAT` 里的 `staple=` 与 `hits=`）。
- 关闭即逐字节还原，不需要断电。
- 站点表、证据与排查见 [docs/STAPLE-R3A.md](STAPLE-R3A.md)。

**菜单改成三页**
- 第 1 页：EV 拨盘屏蔽 · 双显 · 回放对焦框 · 菜单触摸 · UI 60fps · B门 14-bit RAW（不变）
- 第 2 页：**快门音效设置 · STAPLE 增强 · 恢复全部默认**
- 第 3 页：**LUT 参数与浮窗 · SD 卡 LUT 包 · LUT 风格 · 刷新 SD 卡 LUT 包**

**驱动政策调整（重要）**
- 一键注入**不再自动安装 USB 驱动**。项目自带的 libusb-win32 1.4.0 在部分机器上会让
  `libusb_open` 返回 Access denied（表现为"相机没反应 / 检测不到"）。
- 改为：随包附带 **Zadig 2.8**（`host/win_driver/zadig-2.8.exe`，Akeo Consulting 签名，
  FileVersion 2.8.782），**首次使用由用户手动绑定一次**，之后一键注入只做检查。
- **不再在结束自动还驱动**：相机绑定后不会作为磁盘出现；要读卡时运行 `test.ps1 -Restore`
  （会删掉驱动包，下次注入前再跑一次 Zadig）。
- Service Mode 节点（`054C:0336`）仍由注入器在等待时自动补绑。

**补丁（2026-12-10）：外部 issue 处理**

> 起因：一位 V1.32 用户的「触摸完全失效」报告。核对过程与结论见
> [ISSUE-TOUCH-V132.md](ISSUE-TOUCH-V132.md)。本次只动脚本与文档，**未改 `.so` 源码**。

- **`-Quit` 自动清标记**：`host/r3a_inject.py` 的 `--quit` 结尾会删
  `/tmp_bt/addon_live`、`addon_quit`、`addon_off`。以前卸载完还得拔电池（软关机不清 RAM），
  现在卸载完可以直接再注入。
- **便携版 Python 自动补 `_pth`**：`test.ps1` 解析到带 `python*._pth` 的解释器时，
  把 `.toolchain` / `host` / `host\vendor` 写进 `_pth`（幂等，留 `.bak`）。
  修掉「`PYTHONPATH` 被 `_pth` 忽略 → `ModuleNotFoundError: No module named 'usb'`」。
- **`test.ps1 -Build`**：`lut` / `all` / `release` / `core` / `v11-lut` 按名字选模块，
  `-So` / `-Kmod` / `-Gates` 显式参数不再被 `-OneClick` 覆盖。换 `.so` 不必再手动覆盖 `build\`。
- **`prebuilt\addon_lut_v1.1.so`** 入库（529,676 B，SHA256 `D8C721818FA6AB63…`）：
  `-Build v11-lut` 一条命令回退到已知可用的 V1.1 LUT 版。
- **型号门不放宽**：报告建议把临时驱动名当作"读不到型号"放行，但注入器在线校验只要求
  `ILCE-7RM3`（A7R3 也满足），PnP 名是唯一能区分 A7R3 / A7R3A 的环节，故仍保持严格门禁，
  只把失败提示改成"以管理员身份重绑一次"。
- 文档：`docs/ISSUE-TOUCH-V132.md`（核对过程 + 待补日志）、README / FAQ 的卸载与换构建说明。

---

## V1.70（2026-12-09）一键注入稳定化

- `一键注入.cmd` 自提权（全程一次 UAC），`test.ps1 -OneClick` 在同一提权进程里绑/还驱动，
  注入器把 `on_wait_senser` 接进等待循环 —— 相机换驱动后自己翻成 Service Mode（`0x0336`）的
  瞬间就补绑，不再出现 `No devices found`；枚举不到设备时先补绑再重试 6×1.5 s。
- 驱动/型号修正：临时 INF 名补上型号，旧占位名会被识别并按正确名字重绑；
  **型号门禁保持严格**（必须 `ILCE-7RM3A`）。
- live 模块探针不再触发 MSC→Service 切换，前两步从 10~30 s 降到 < 1 s。
- **原生 4:3 实验下线**：实机确认「能选到 4:3 尺寸、但可拍张数变 0」，根因在 R3A 尺寸/容量链
  （`GetStillSize` 表里没有 4:3 行），不在菜单层。

## V1.50（2026-12-09）

- **实时 LUT 浮窗**：取景页长按 Fn/MENU/C1~C4 弹出 168×416 侧边浮窗，一屏 7 行调
  「风格 + 强度/对比度/饱和度/高光/阴影/褪色」；OK 确认、MENU 取消并还原快照、
  半按 S1 可退出且对焦透传、可左右停靠；默认唤出键 = 长按 Fn。
- **LUT 内核增强（ABI v2）**：PP(S-Log/HLG) 自动旁路；强度 10%–200%（20 档）；
  `.zplook`（ZPLOOK01）相对矩阵；两种容器可混放，旧 `.bin` 完全不变。
- **画幅站点定位**：4:3 主站点与 B门 14-bit 补丁区已用原始字节序列精确定位，
  但按 fail-closed 原则本轮不进菜单。
- **UI 60fps 加速改为默认开**（第 1 页可关，`quit` 可卸载）。

## V1.40（2026-12-08）

- **UI 60fps 加速**（第 1 页开关，默认关、可卸载）。
- **LUT 高光 / 阴影**；对比度/饱和度/高光/阴影统一 **-6..+6 十三档**。
- **单色 look 保护**（饱和度自动归零）。
- **EV 拨盘去重**（修一次点击走两行）。
- 「恢复全部默认设置」改为**二次确认弹窗**（防误触）。

## V1.32

- 修复二级菜单下滑在列表末尾回绕（末尾几条选不到）：下滑前先读列表条数，到末尾停住。

## V1.31

- 支持**同时导入多个 LUT 包**：相机端扫描 `LUT\` / `ZVC\` 下所有 `*.bin` 合并成一个目录
  （上限 64 个 look / 8 个包），第 2 页新增「SD 卡 LUT 包」选择器。
- 内核目录上限 18 → 64，并新增强制重载指令（丢 digest 也能刷新）。
- 随包附 **6 个 LUT 包**（`lut/`，共 60 个 look，GPL-3.0）。

## V1.3

- 移除画幅遮罩两项（只有菜单、没有可用钩子，属死项）；列入待开发（TOBE）。
- 第 1 页现为 4 项。

## V1.2

- 新增 **2 个原生二级菜单**（快门音效设置 / LUT 参数调整）+ 触摸点选、
  上下滑动整页翻 6 行、右下角触摸返回，均已实机验证。

## V1.1

- 新增 **FL4 内核模块**（`prebuilt/a7r3_fl4_r3a.ko`）—— LUT 真正作用于画面。
- 内核侧见 [docs/FL4-R3A.md](FL4-R3A.md)，使用与制作见 [docs/LUT-GUIDE.md](LUT-GUIDE.md)。

## V1.00

- 把 [a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
  （A7R3 v3.10）移植到 A7R3A：第 7 大类拓展菜单，纯 RAM 注入。
