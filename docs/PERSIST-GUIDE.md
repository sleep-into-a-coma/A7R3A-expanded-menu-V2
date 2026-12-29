# A7R3A 可选固化指南（V2.22fix / PC）

> **版本范围（2026-12-30）**：本文档与下载/校验值对应当前 **V2.22fix 可选固化包**
> `A7R3A-Persist-V2.22fix-Optional.zip`，包内 addon 为最终 clean 构建 `5675fd9c…`
> （2,434,076 B），FL4 `6b6c7564…`、DMA `263e6b77…` 与 ABI 2 loader `ffaabdd…` 未变。
> 该 ZIP 已重建并通过离线校验；**其安装器整套流程本轮未重新真机执行**。
> 2026-12-30 的真实记录是同一最终 clean addon + FL4 + loader 从 A 槽 `seq=9` 冷启动；
> V2.21 的完整安装器流程记录保留为历史证据。本文中的 V2.21 失败/成功记录均指历史版本。

> 适用：**Sony ILCE-7RM3A（A7R3A），fw 1.00 / build `37161_01.2021032401`**  
> 环境：Windows 10/11 64 位、Python 3.8+、管理员权限  
> 配套菜单：**V2.22fix（上游 v3.4 移植版）**，可选固化包 `A7R3A-Persist-V2.22fix-Optional.zip`
> 最后更新：2026-12-30（V2.22fix 载荷已冷启动；新安装器 ZIP 未整套真机重跑）

## 0. 先看结论

> ## ⚠️ 这是高风险的可选功能，默认不安装
>
> 本指南中的“固化”会修改**相机内部 Flash**，不是普通的纯 RAM 注入。
> 错误、机型/固件不匹配、与其它固化包混用、兼容性失败，或写入过程中断电，
> **都可能导致相机无法开机/变砖，严重时只能通过服务模式或维修恢复**。
> 自动备份不能保证恢复所有故障。
>
> **如果你不接受这种风险，请不要继续执行任何固化命令。**
> 直接用 V2.22fix 主 ZIP 的 `一键注入.cmd`，或 Android APK 2.0.2fix；两者都只做纯 RAM 注入，
> 不写 Flash，拔电池即恢复。

| 你的需求 | 应使用 |
|---|---|
| 偶尔使用拓展菜单，愿意每次开机后重新注入 | **默认纯 RAM 一键注入**，不要固化 |
| 希望每次冷启动自动出现拓展菜单，并已备份、能接受变砖风险 | 本指南的 PC 可选固化包 |
| 只有手机、没有 Windows 电脑 | 只用 Android APK 2.0.2fix；**手机端不支持固化** |
| 相机不是 A7R3A，或固件不是 fw 1.00 | **停止**，不要使用本指南 |

> 本指南的风险顺序、确认步骤与回滚原则参考了上游
> [`feat-r3a固化` 的 ONE-CLICK-PERSIST.md](https://github.com/1219864497a-tech/A7R3A-expanded-menu/blob/feat-r3a%E5%9B%BA%E5%8C%96/docs/ONE-CLICK-PERSIST.md)。
> 但上游默认包是 **ABI 3**；本指南、V2 菜单与持久包是 **ABI 2**。上游的产物版本、
> 校验值、loader 行为与固件检查不能直接套用到本包，两套二进制不能混用。

## 1. 已验证范围与当前 V2.22fix 组合

这段很重要，避免把历史成功或单项功能误解为所有功能都已验收。

### 已经实测成功的记录

- **2026-12-30（当前 V2.22fix 载荷，最新）**：最终 clean addon `5675fd9c…`
  （2,434,076 B）+ FL4 `6b6c7564…` + ABI 2 loader 在本机 ILCE-7RM3A 上从 A 槽
  `seq=9` 完成真冷启动，SD `STATE.BIN=OK slot=A seq=9`。只读 smoke：
  `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、`FL4_AUX=1`、`TMPFS_RC=0`；`addon.log`
  有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、`SDK_ASPECT43_NOOP=0`、
  `SDK_CFG_LOAD=0x58`、`SDK_STAPLE_READY=0x10000`、`SDK_STAPLE_SET=0x1`、
  `SDK_INSTALL_COMPLETE`，无 `SDK_FAULT`；LIRO 状态为 `LIRO_HOOKED=0x2`、
  `LIRO_MODE=0x8`、`LIRO_MENU=0`。完整记录见可选固化包内
  `docs\REAL-DEVICE-RESULT-20261230.md`。
  用户同日还在**预清理测试构建** `6e10b446…` 上实际开启/关闭“插灯曝光模拟”，确认不再
  卡死，日志命中 `LIRO_RESTORE_DEFER → WAIT_MENU → SETTLE → TRY=0x1 → DONE=0x1`；
  最终 clean 构建移除了未参与该路径的 C1 探针并通过冷启动，本轮没有再次逐项切换开关。
- **2026-12-29（历史 V2.21 可选包）**：以 addon `97c1bb31…`（2,275,612 B）+ FL4
  `6b6c7564…`（50,944 B）完成真冷启动；SD 状态为 `STATE.BIN=OK slot=B seq=3`，
  `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、`FL4_AUX=1`、`TMPFS_RC=0`；
  `addon.log` 有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、`SDK_ASPECT43_NOOP=0`、
  `SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`、`SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、
  `SDK_KMOD_DMA=LOADED`、`HOOK_OK`，无 `SDK_FAULT`。用户真机复测通过。完整日志证据见
  可选固化包 `docs\REAL-DEVICE-RESULT-20261229.md`。
- **2026-12-28（更早历史）**：在本机 ILCE-7RM3A 上用较早的 `d89bde13…` 插件（2,265,592 B）
  完成固化并真冷启动；第 7 类“拓展菜单”出现，`STATE.BIN=OK slot=A seq=1`，
  `ARMED_RC=0`、`SDK_LUT_ABI=0x2`、`SDK_INSTALL_COMPLETE`、`SDK_WB_READY=0x1`。
- 2026-12-29 的历史现场中，G: 槽 A 保留 2026-12-28 的 d89 + `1723b6bb…` 组合；B 槽先以
  新 FL4 + 旧 addon `426be539…` 写 `seq=2` 发生启动崩溃，最终以 `seq=3` 写入完整
  V2.21 组合后成功。失败现场备份在制作机，不随发布包分发。

### 当前 V2.22fix 可选包内载荷

- addon **`5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`**
  （2,434,076 B）：V2.22fix 最终 clean 构建，恢复 A7R3A LIRO“插灯曝光模拟”与 mode 8，
  关闭时等待菜单退出、实时取景就绪并稳定 300 ms 后才由后台 tick 发送原厂 `mounted`；
  包含 STAPLE `-EBUSY` 容忍、aspect43 启动延迟重建与菜单内即时切换拆分，保留 WB_EXT、
  USB RAW 延迟激活、相册删除确认弹窗上键修复、aspect43 修复与 `SDK_INSTALL_COMPLETE`
  健康标记。移除已废弃的 Shot Result Preview 命令路线与 C1 研究探针。
- FL4 **`6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`**
  （50,944 B，未变）：
  1. **WB LPF 阻尼实现**：在 A7R3A 的 WB aim 钩子内用 Q8 定点滤波实现
     FAST / SLOW / VERY_SLOW / FREEZE；关闭阻尼或回到 STOCK 时复位，LOCK 路径保持冻结，
     `QUERY` 返回实际的 `lpf_applied`。不依赖尚未定位的 A7R3 固件 LPF 系数表。
  2. **健康门竞态修复**：`FD_ABI (0x7E5F)` 直接返回不可变常量 ABI 2；`FD_STAT (0x7E59)`
     在写锁忙时跳过本次诊断并返回 0，不再让 loader 的健康重探得到 `EBUSY`。其它 FL4
     控制仍使用原写锁，loader 与 `/etc` 均未改动。
- DMA `263e6b77…`（10,512 B）与 ABI 2 loader 变体 `ffaabdd…`（225,952 B）保持不变；
  SD 槽 A 母本已按 V2.22fix clean addon/FL4 重新生成（`seq=1`），清单见
  `SD_CARD-SHA256SUMS.txt`。
- **安装器整套流程边界**：上述 2026-12-30 记录验证最终载荷通过持久化槽/loader 的真实
  冷启动；V2.22fix 可选 ZIP 的解压 → `一键固化.cmd` → 写入整套流程本轮未重新真机执行。
  最近一次完整可选 ZIP 安装到冷启动的真机记录是 2026-12-29 的 V2.21 历史包。

### V2.21 历史可选包内载荷

- addon **`97c1bb313af6ff8774ef59bdf0fa7cc29cad1f781ed057129c5e21783b9179b7`**
  （2,275,612 B）：在 V2.20 `426be539…` 上加入 aspect43 启动守卫
  （状态一致时 no-op 并记录 `SDK_ASPECT43_NOOP=`），见
  `docs\REAL-DEVICE-RESULT-20261229.md`。

### 本次没有宣称的边界

- 新可选 ZIP 安装器流程未重跑；2026-12-30 只验证同一最终 clean 载荷组合的冷启动。
  当前 clean 构建没有再次逐项切换 LIRO 开关；该开关修复由预清理构建的真机测试覆盖。
- 本次真机日志只有 `SDK_ASPECT43_NOOP=0`，**没有真正开启/关闭 4:3 的 `SET=1` 记录**；
  aspect43 的 4:3 运行时重建/3:2 回退与 JPEG 单独拍摄修复尚未单独真机复测。
- LPF 阻尼已由用户真机复测通过，但日志不记录各档位的视觉差异，不能据此补写具体档位数值。
- PTP RAW 日志到 `BURST15_OK`/`HOOK_OK`（历史 V2.21 记录），实际拍照后拉帧、手机预览与
  PC 传输仍无成功验收记录。
- 手机 APK 已重建为 2.0.2fix 并完成离线签名/载荷校验，但 UI、Git 更新、SAF 资源写入、
  RAM LUT 与拍照→拉帧→显示未在本轮真机验收。
- V2.22fix 固化包已完成 86 项持久化/SD 布局/安全测试（45 项因制作机无 Zig 编译器按既有
  条件跳过）、归档 CRC 与载荷 SHA-256 核对；这些不能替代后续功能验收。

## 2. 获取、版本与校验

### 文件位置

从 [V2.22fix Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.22fix)
单独下载以下两个文件：

- `A7R3A-Persist-V2.22fix-Optional.zip`
- `A7R3A-Persist-V2.22fix-Optional-SHA256SUMS.txt`

文件信息：

| 项 | 值 |
|---|---|
| 可选固化 ZIP 大小 | 15,969,473 B |
| 可选固化 ZIP SHA-256 | `15f4c32a6e4babd27ed2020d36bd19698077574b7d6960b6344c1ff4436e642a` |
| 内置菜单 addon | `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`（2,434,076 B） |
| 内置 WB FL4 | `6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`（50,944 B） |
| 内置 A7R3A DMA | `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`（10,512 B） |
| ABI 2 loader 变体 | `ffaabddac0bdc663e4a326c7e6858d3e461fdc38242db5355517840500ea8741`（225,952 B） |

> FL4 与 DMA 的完整校验值以包内 `prebuilt\oneclick-v2-a7r3a-20261228\SHA256SUMS.txt`、
> `SD_CARD-SHA256SUMS.txt` 和 `V2-BUNDLE-SHA256SUMS.txt` 为准。
> 目录名中的 `20261228` 是历史命名，当前内容已更新为 V2.22fix 产物（addon `5675fd9c…`、
> FL4 `6b6c7564…`）。

### 校验下载

在下载目录打开 PowerShell，执行：

```powershell
Get-FileHash .\A7R3A-Persist-V2.22fix-Optional.zip -Algorithm SHA256
Get-Content .\A7R3A-Persist-V2.22fix-Optional-SHA256SUMS.txt
```

PowerShell 输出的哈希应与校验文件及上表的
`15f4c32a6e4babd27ed2020d36bd19698077574b7d6960b6344c1ff4436e642a` 完全一致
（大小写不敏感）。**不一致就不要解压运行。**

### 不要混用的包

- 本包固定要求 V2 的 **ABI 2** loader/FL4；上游默认 ABI 3 固化包不能与本包混用。
- 上游 [参考指南](https://github.com/1219864497a-tech/A7R3A-expanded-menu/blob/feat-r3a%E5%9B%BA%E5%8C%96/docs/ONE-CLICK-PERSIST.md)
  与上游默认包的 ABI 3 产物只可用于理解流程和风险顺序，不能把其中的版本号、产物哈希或
  loader 判定套用到本包，更不能把两边的槽文件混装。
- 不要使用 A7R3（不带 A）的偏移、内核模块或固化工具。
- 不要把本包的 `SD_CARD` 文件配给其它 loader，也不要用其它一键固化包升级本包。
- 可选包是 PC-only；手机 APK 不会调用它，也没有写 Flash 的入口。

## 3. 准备清单

在运行任何固化命令前逐项确认：

- [ ] 相机为 **ILCE-7RM3A**，固件 **1.00**，不是改过名称的其它机型。
- [ ] 相机电量至少 50%，最好使用假电池/持续供电。
- [ ] Windows 10/11 64 位；已安装 Python 3.8+ 64 位；当前账户可批准管理员权限（UAC）。
- [ ] 使用数据线直连电脑，不经过 USB Hub；系统能识别相机。
- [ ] 相机 `MENU → 设置 → USB连接` 设为 **大容量存储**。
- [ ] 已把 SD 卡中重要的照片/配置备份到电脑；尤其是两张卡都使用时。
- [ ] 解压到本地短路径（例如 `D:\A7R3A-Persist\`），**不要在 ZIP 内直接双击**。
- [ ] 解压后已阅读包内 `README.md` 和 `docs\ONE-CLICK-PERSIST.md`。
- [ ] 确认准备接受“可能无法开机/变砖”的风险；否则到此停止。

> **供电是硬要求**：写 `/etc` 的时候如果断电，风险远高于普通程序失败。
> 首次安装/升级的只读 `nflasha10` 全量备份可能持续约 10–60 分钟，期间必须保持 USB
> 连接和相机供电稳定。不要在手提电脑即将休眠时运行。

### 相机里已经装有其它固化包？

本脚本能识别部分已知 loader，并会在全量备份后替换为 ABI 2 版本。但这可能改变你原来的
持久化环境。**已有其它固化、或不确定 `/etc/A7R3PRE.SO` 里是什么时，先备份并读包内
`docs\ONE-CLICK-PERSIST.md` 的来源/兼容部分；不要直接与其它 ABI 3 包交替升级。**

### 可选的只读预检

新手不需要自行做这一步：`一键固化.cmd` 本身会检查 `/etc`。如果这是全新相机，想先确认
WBI 快照和选卡状态，可以在**管理员 PowerShell** 中、进入解压目录后执行下面的只读流程：

```powershell
python -u host\win_usb_driver.py auto-bind
try { python -u tools\preflight_camera_readonly.py } finally { python -u host\win_usb_driver.py restore }
```

第一条命令会临时绑定 USB 驱动；`finally` 会尝试还原。**如果脚本中途被终止，仍应手动运行：**

```powershell
python -u host\win_usb_driver.py restore
```

预检只读取 `/proc`、`/etc`、SD 挂载和日志，不写 SD、不写 Flash、不加载模块。它需要管理员
权限，不能直接在普通终端或无驱动绑定状态下运行。

## 4. 一键固化：逐步操作

以下步骤只在接受风险后执行。

1. **解压并进入目录**  
   建议放在 `D:\A7R3A-Persist\` 这类简短、本地、非只读路径下。不要直接在 ZIP 预览中运行。

2. **连接相机**  
   相机开机，设为“大容量存储”，用数据线直连电脑。确认电池/供电稳定。

3. **双击 `一键固化.cmd`**  
   它会请求管理员权限。启动窗口会显示英文 `HIGH-RISK` 警告，中文 helper 再次说明
   “可能无法启动/变砖”，并要求输入大写 **`AGREE`**。  
   **不输入或关闭窗口即停止，不会写 SD 或相机。**

4. **脚本校验安装包**  
   它会核对 addon、FL4、DMA、ABI 2 loader 的大小和 SHA-256，并拒绝不匹配的文件。
   内核/ABI 检查未通过时不要用 `--plugin` 强行绕过，除非你完全清楚自己在做什么。

5. **脚本准备 SD 卡**  
   首次运行时，如果有多张相机卡，脚本会自动把同一包准备到所有相机 SD，避免 loader
   选中的内部卡没有槽。之后重复运行会优先选择唯一 `STATE=OK` 的活动卡；可用
   `--all-sd` 强制同步，或 `--sd X:\` 明确指定一张（高级选项）。

   写 SD 前会再次要求输入大写 **`YES`**。它会先写/核对 `A7R3EXT\A7R3_DMA.KO`，再写
   `A7R3EXT\PERSIST` 的载荷和最后提交的清单。已有不同内容的 DMA 时，脚本会拒绝覆盖。

6. **连接相机并检查 `/etc`**  
   脚本自动绑定临时 `libusb-win32` 驱动，读取相机 `/etc` 和 loader 状态。
   - 已是当前同版：报告已安装，不重复写 `/etc`。
   - 全新/旧版/可修复：先准备 RAM tmpfs，并做只读全量 `/dev/nflasha10` 备份。
   - 遇到未知 `/etc/ld.so.preload`、损坏槽、`STATE=TRYING` 等：会停止，不会强行覆盖。

7. **等待全量备份并做最后一次确认**  
   备份通常需要 10–60 分钟，保持供电和 USB 连接。备份完成后，脚本会再次警告：
   即将写入 `/etc/A7R3PRE.SO` 和 `/etc/ld.so.preload`，写错/断电仍可能变砖。
   只有输入大写 **`YES`** 才会改 Flash。脚本用 `.NEW` 临时文件校验后改名，并保留旧版
   `/etc/A7R3PRE.PREV` 供后续恢复。
   写入前也会检查 `/etc` 剩余空间；A7R3A 的 BusyBox 没有 `df` applet，脚本会自动跳过
   数值预检，**这不是失败**。真正的保护是 `.NEW` 写入校验通过后才改名，空间不足或校验失败
   时活动 loader 尚未被替换。

8. **看到“一键固化成功”后准备冷启动**  
   按屏幕提示操作：关闭相机 → 拔 USB 线 → 拔电池至少 10 秒再装回（必须真正断电冷启动，
   不能只按开机或软重启）。开机时先不要接 USB。

9. **等待自动加载**  
   loader 通常在开机约 5 秒后开始等待 SD/Fsys 就绪，每秒重试，最长 300 秒；健康检查还
   可能再花约 30 秒。按 `MENU`，出现 **第 7 类“拓展菜单”** 即说明自动加载成功。
   国行相机没有“认证标识/一键固化”菜单项是正常的，不需要它。

10. **保留备份**  
    备份目录在解压目录的 `build\oneclick-backup-*`。它包含相机内部 Flash 数据，请保存
    到独立位置，**不要上传到公开网盘/issue**。备份是你的恢复依据，不是发布包的一部分。

> 脚本重复运行有幂等/防冲突逻辑，但**不要**为了“试试看”在同一个开机周期反复刷写或
> 更换 ABI 包。每次升级后都按完整冷启动流程确认，保留旧槽和备份。

### 4.1 一键脚本判定速查

**SD 卡 `A7R3EXT\PERSIST`**

| 现场 | 一键脚本动作 | 说明 |
|---|---|---|
| 空布局 | 写槽 A `seq=1` | 需要输入 `YES` |
| 已是本包同一载荷 | `ready`，跳过写入 | 连 DMA 也不会重复写 |
| `STATE=OK`，载荷不同 | 保留活动槽与 `STATE.BIN`，新包写另一槽更高 `seq` | 旧槽是回滚保险 |
| 另一槽有同包、更高 `seq`、尚未冷启动验证 | 识别为待验证，不重复写 | 等待冷启动 |
| 另一槽有待验证但与本次包不同的内容 | 拒绝 | 不覆盖未验证槽 |
| 有有效旧槽但没有 `STATE`，且内容不同 | 拒绝 | 见 6.3 的受控恢复流程 |
| `STATE=TRYING`、`STATE` 损坏、清单/载荷损坏 | 拒绝 | 不要用 `--force` 绕过 |
| 存在 `DISABLE` | 视为用户要重新启用，仅删除该标记 | 这是写 SD 的动作 |

**相机 `/etc`**

| 现场 | 一键脚本动作 | 是否写 Flash |
|---|---|---|
| loader 是本包版本且 `ld.so.preload` 正确 | 已安装，结束 | 否 |
| 两个文件都缺失 | 首次安装：备份后写入 | 是 |
| 已知旧版 loader 且 preload 指向保留路径 | 升级：旧版另存 `.PREV` 后替换 | 是 |
| loader 正确但 preload 缺失/为空 | 只修复 preload | 是 |
| preload 指向保留路径但 loader 缺失 | 重传并修复 loader | 是 |
| preload 含未知内容，或关键文件不是普通文件 | 拒绝 | 否 |

## 5. 冷启动后怎么确认成功

### 5.1 菜单验证

`MENU` 第 7 个大类出现“拓展菜单”即成功；进入确认能看到 V2.22fix 的功能页面即可。
请同时检查前一小节提到的 `STATE.BIN=OK`（下面）。

### 5.2 SD 状态验证

把 SD 插回电脑或让相机以读卡器模式连接，在解压目录运行：

```powershell
python -B persist\persist_sd_layout.py show --sd X:\A7R3EXT\PERSIST
```

把 `X:` 换成实际卡符。成功冷启动后应看到有效槽和 `OK` 状态；首次安装时通常为
`slot=A, seq=1`，从旧版升级时新的非活动槽需要一次成功冷启动验证后才会转正。
2026-12-30 最终 clean 载荷在 G: A 槽 `seq=9` 上成功冷启动，状态为
`OK slot=A seq=9`；2026-12-29 历史 V2.21 在已有旧槽 A 的 G: 上升级到 B `seq=3`，
成功冷启动后状态为 `OK slot=B seq=3`。

### 5.3 相机只读日志（可选）

成功日志包含以下标记（2026-12-29 V2.21 与 2026-12-30 V2.22fix 现场已核对）：

```text
ARMED_RC=0
SDK_LUT_ABI=0x2
SDK_WB_READY=0x1
SDK_INSTALL_COMPLETE
```

进一步应同时看到：

- `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`；`FL4_AUX=1` 表示 FL4 已出现在模块列表。
- `/tmp_bt/addon.log` 中有 `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、`SDK_INSTALL_COMPLETE`，
  且无 `SDK_FAULT`；若配置含 `aspect43=0`，V2.22fix 还应出现 `SDK_ASPECT43_NOOP=0`，
  并可核对 `LIRO_HOOKED=0x2`、`LIRO_MODE=0x8`。
- 相机写入的 SD `STATE.BIN` 指向本次冷启动选中的槽，状态为 `OK`。

2026-12-30 V2.22fix clean 载荷实测记录了 `SDK_CFG_LOAD=0x58`、
`SDK_STAPLE_READY=0x10000`、`SDK_STAPLE_SET=0x1`；2026-12-29 历史 V2.21 还记录了
`SDK_CFG_LOAD=0x57`、`SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、
`HOOK_OK`。如果未出现菜单或日志不符合上面的条件，按下一节停止并排查；不要靠反复删文件重试。

### 5.4 结果码速查

`/tmp_bt/a7r3_persist_smoke_result.txt` 的 `ARMED_RC=` 是 ABI 2 持久 loader 的启动结果码：

| ARMED_RC | 含义 | 处理 |
|---:|---|---|
| 0 | 启动与健康检查通过 | 检查菜单和 `STATE=OK` |
| 1 | `DISABLE` 旁路，未加载插件/FL4 | 删除 `DISABLE` 后冷启动 |
| 5 | 没有可用槽（未找到有效清单/载荷） | 检查选卡和槽文件，见 6.2 |
| 6 | 上次启动留下 `STATE=TRYING`，本次拒绝重试 | **不是新的加载失败**；按 6.3 处理 |
| 10 / 11 / 12 | 分别在 FL4、插件 dlopen、grace 阶段失败 | 保留日志，不要删槽重试 |
| 13 | grace 后的健康检查失败（FAIL_HEALTH） | 2026-12-29 旧 FL4 失败现场见 6.3；V2.21 已修复 |
| 16 | `/tmp_bt` tmpfs 准备失败 | 保留现场，不要继续写 |

`FL4_STEP=8` 表示 FL4 的 SHA、`init_module`、模块列表、ABI 与 STAT 初始探针全部通过。
例如 2026-12-29 早期失败现场同时有 `FL4_STEP=8`、健康日志、`ARMED_RC=13`，说明失败发生在
FL4 加载完成之后、健康检查再次探 FL4/读日志的环节，而不是“FL4 没加载”。

## 6. 没出现菜单 / 常见问题

> **先停手，不要连续拔电池硬试、不要格式化 SD、不要删除槽或 `STATE.BIN`、
> 不要盲目 `recover --force`。** 保留现场和日志。

### 6.1 干净相机的 WBI 快照陷阱

A7R3A 若启用了 WBI 快照，且 `/dev/nflasha5` 前 64 B 仍是有效的 `WBI1` 头，可能即使拔了
电池也只是恢复旧内存镜像，导致 `/etc/ld.so.preload` 没机会执行，看起来像“固化没生效”。
历史测试机就遇到过：`/proc/ssboot/state=snapshot`，`im.elf` maps 中没有 loader；
自 `/etc` 安装的 loader 其实并未被运行。

**这一步不会由 `一键固化.cmd` 自动执行。** 如果确认遇到该情况，并且你**明确授权、理解
它不在 `nflasha10` 全量备份的可恢复范围内**，可在管理员 PowerShell、包根目录运行官方接口
封装工具：

```powershell
python -u host\win_usb_driver.py auto-bind
try { python -u tools\wbi_drop_a7r3a.py } finally { python -u host\win_usb_driver.py restore }
```

该工具先只读备份原 64 B 到包内 `build\wbi-backup-*\`，再调用相机官方
`/sys/power/image_drop`，最后回读检查头是否变为全零；它**不 raw 写 `/dev/nflasha5`**。
备份文件属于个人数据，不随发布包分发，也不要公开上传。不要在供电不稳、机型/固件不符，
或没有明确理解这一步影响时运行它；**不要改用其它工具直接写 flash**。处理后再做一次拔电池
至少 10 秒的冷启动，再检查菜单/状态。

### 6.2 双卡选错盘符 / 无有效槽

相机内部 loader 可能选择与 Windows 盘符不同的卡，历史测试机最终选的是内部 `B:` 对应的
Windows `G:`，不是先写入的 `F:`。如果只写了一棵树，而 loader 选了另一张没有
`PERSIST` 的卡，就会看不到菜单。新版脚本首次会准备所有相机 SD；若你手动只写过一张，
可用高级选项同步全部：

```powershell
python -u host\oneclick_persist_a7r3a.py --all-sd --yes
```

再按说明冷启动。也可以只针对确认的活动卡：

```powershell
python -u host\oneclick_persist_a7r3a.py --sd G:\ --yes
```

`--sd` 与 `--all-sd` 互斥；`--yes` 只适合已读懂说明并确认目标的高级用户。

**活动卡不等于配置卡**：测试机上 loader 最终选择 G:，但菜单读取的
`F:\A7R3EXT\CONFIG.CFG` 中启用了 `wb.mode=1`、`wb.takeover=1`、`wb.lock=2`、
`wb.damp=0`；启动日志中的 `SDK_CFG_LOAD=0x56` 与配置已被应用相符。也就是说，
**只看 loader 选中的卡的 `PERSIST` 目录没有 `CONFIG.CFG`，不能推断 WB 扩展未启用。**
排查 6.3 的健康门问题或 WB 行为时，要同时检查相机当前可见的每一张 SD 卡上的
`A7R3EXT\CONFIG.CFG`。

### 6.3 `STATE.BIN` 停在 `TRYING` 或槽验证失败

**先停手**，不要连续拔电池硬试、不要格式化 SD、不要删除槽清单或手工删 `STATE.BIN`，
也不要 `recover --force`。`TRYING` 表示上次启动在写入 `OK` 前结束；下一次启动 loader
会按策略拒绝加载（`ARMED_RC=6`），不会自动重试同一版本。此时相机可以按原厂方式启动，
只是不会自动加载扩展菜单。想先稳定进入原厂流程，可在 `A7R3EXT\PERSIST\` 放空文件
`DISABLE` 再冷启动；这会中止自动加载，但不会修复槽或 `STATE`。

**第 1 步：保存现场与备份。** 正常关机后，把整张 SD 的
`X:\A7R3EXT\PERSIST`（包括 `STATE.BIN`、A/B 两个槽的全部文件）复制到电脑上的独立备份位置；
同时保留解压包里的 `build\oneclick-backup-*`。读取并保存 `/tmp_bt/a7r3_persist_smoke_result.txt`、
`/tmp_bt/addon.log` 和槽状态后，再继续。不要把日志或 `STATE.BIN` 覆盖掉。

**第 2 步：判断是否为已知启动问题。** 2026-12-29 先后出现过两种失败：

- **FL4 健康门竞态（旧 FL4 `1723b6bb…`）**：loader 完整无误（225,952 B，MD5
  `01a4f0f9a40ba598547613be3d0a957f`），`ARMED_RC=13`（FAIL_HEALTH）、`FL4_STEP=8`、
  `FL4_RC=0`、`FL4_AUX=1`、`TMPFS_RC=0`；`addon.log` 有 `SDK_LUT_ABI=0x2` 和
  `SDK_INSTALL_COMPLETE`，没有 `SDK_FAULT`；另一张卡上的 `CONFIG.CFG` 启用了 WB 扩展，
  菜单每 500 ms 查询 FL4，旧 FL4 的写钩子遇到并发写直接返回 `EBUSY`，loader 随后的健康
  重探因此失败。V2.21 FL4 `6b6c7564…` 让 ABI 探针直接返回常量、STAT 探针在锁忙时返回成功
  （跳过本次诊断），并在 WB 钩子内实现 LPF 阻尼。
- **aspect43 启动崩溃（旧 addon `426be539…`）**：配置含 `aspect43=0` 时，启动应用配置阶段
  重复执行关闭路径，`SDK_FAULT=0xb`（SIGSEGV）、`ARMED_RC=12`（FAIL_GRACE），失败在
  健康门之前。V2.21 addon `97c1bb31…` 在目标状态与当前一致时直接返回并记录
  `SDK_ASPECT43_NOOP=…`。

两种现象都说明 loader 与固件没有损坏；V2.22fix 包已继承两项修复。请使用完整
V2.22fix 包，不要自行混用其它 FL4 或 ABI 3 文件；旧 V2.20 包仍带上述风险。

**第 3 步：先写入更高序号的修复槽，再执行 `recover`。** 只有在拿到同一份已校验、
ABI 2 的 V2.22fix（或更新）修复包后，才按下列受控流程处理。以下示例假设失败槽是 A `seq=1`、修复包来自
新解压目录 `D:\A7R3A-Persist-new`；若失败槽不同，必须写另一槽并使用严格更高的 `seq`：

```powershell
$sd = 'X:\A7R3EXT\PERSIST'
Copy-Item -Recurse $sd "E:\A7R3A-Backup\PERSIST-$(Get-Date -Format yyyyMMdd-HHmmss)"
python -B persist\persist_sd_layout.py show --sd $sd
Copy-Item "$sd\STATE.BIN" "$sd\STATE.TRYING.bak" -ErrorAction SilentlyContinue

# 只写另一槽，不要把新载荷覆盖到失败的 A 槽
python -B persist\persist_sd_layout.py install --sd $sd --slot B --seq 2 `
  --plugin 'D:\A7R3A-Persist-new\prebuilt\oneclick-v2-a7r3a-20261228\addon_lut.so' `
  --fl4    'D:\A7R3A-Persist-new\prebuilt\oneclick-v2-a7r3a-20261228\a7r3_fl4_r3a.ko'
python -B persist\persist_sd_layout.py show --sd $sd
python -B persist\persist_sd_layout.py recover --sd $sd
```

- 成功写入 B 后，`show` 应显示 A 旧槽未变、B 新槽有效且 `seq` 更高，`STATE` 暂时仍是
  `TRYING slot=A`。`install` 不会改 A 槽或 `STATE.BIN`；B 槽为空时不要加 `--force`。
- 只有在 B 已成为最高有效槽后，`recover` 才会删除 `STATE.BIN`，并报告 clean-boot winner
  是 B。**如果 `recover` 拒绝（原失败的 A 仍是最高有效槽），这是正确的保护；不要加
  `--force`，也不要手工删除 `STATE.BIN`**，应先把有效、更高序号的修复槽准备好。
- 不要试图用一键脚本替代这一特殊恢复：一键脚本对 `TRYING` 会直接拒绝；即使手工删了
  `STATE`，只保留旧 A 槽且新包不同，它也会因“有效旧槽无 STATE 且载荷不同”而拒绝。
  正常 `STATE=OK` 时的 A/B 更新才使用一键流程；本流程是操作手册 5.1 的受控扩展。
- 2026-12-29 已在真实 G: 上分两步完成受控流程：先以 B 槽 `seq=2` 写入 `426be539…` 菜单与
  `6b6c7564…` FL4，原 A 槽和 `STATE.BIN` 在写入后逐字节未变，随后 `recover` 才删除
  `STATE.BIN`。该 B `seq=2` 因旧 addon 的 aspect43 启动崩溃失败后，保留该现场并以
  **B `seq=3`** 写入带守卫 addon `97c1bb31…` + FL4 `6b6c7564…`；再次 `recover` 后冷启动成功。
  G: 保留 `STATE.TRYING.ARMED13.bak` 与 `STATE.TRYING.FAULT12.bak`。完整备份在操作前已核对。
  **一次失败的槽不能原地覆盖为同序号；必须继续写更高 `seq` 或换另一槽。**

**第 4 步：冷启动验收。** 关机、拔 USB、拔电池至少 10 秒，再按第 5 节检查。成功标准是
`ARMED_RC=0`、`STATE.BIN=OK` 指向修复槽、日志有 ABI 2 与 `SDK_INSTALL_COMPLETE`、无
`SDK_FAULT`；若配置含 `aspect43=0`，还应有 `SDK_ASPECT43_NOOP=0`。V2.21 本次为
`STATE.BIN=OK slot=B seq=3`，已验收通过。若仍失败，保留新槽、旧槽和全部日志，不要继续
删状态或换文件硬试。

### 6.4 USB 驱动/退出码异常

- 脚本最后会还原 Windows 相机驱动；若驱动还原失败（常见退出码 70），在管理员 PowerShell、
  包根目录运行：

  ```powershell
  python -u host\win_usb_driver.py restore
  ```

- 如果相机停在 `0x0336` 服务模式且无驱动绑定，不要反复重试；按包内指南执行还原，必要时
  拔 USB、关机、拔电池 10 秒后开机回到正常大容量存储（A7R3A 的 USB MSC 设备 ID 为
  `054C:0D99`，PC Remote 模式为 `054C:0D9B`；以系统实际显示为准）。
- 首次在全新的 Windows 上运行时，若 `pnputil` 安装随包临时驱动报证书错误
  `0x800B0109`（`2148204809`），按包内说明先用随包 Zadig 2.8 手动执行一次
  Replace Driver，让系统信任随包驱动证书，再回到一键流程；不要改用来源不明的驱动。
- 若提示“驱动已绑定，但 libusb 打不开 … Access denied”，可能是同一进程里残留的旧
  libusb 上下文缓存。关闭脚本、还原驱动后用全新进程重试，不要在同一进程里反复重装。
- 等待 Service Mode 时若相机枚举成 `054C:0994`，这是休眠/充电 HID 节点，不是相机损坏；
  应终止等待、还原驱动、拔 USB，关机重新上电后再试。
- 若显示“未知 preload/关键文件非普通文件/挂载异常”，这是脚本的 fail-closed 保护，
  **不要**手工删除 `/etc/ld.so.preload` 或强行改名绕过。

### 6.5 其它需要立即停止的情况

- 相机型号不是 A7R3A、固件版本不是 1.00，或把 A7R3 的文件拿来用。
- 写 `/etc` 前断电、USB 断开、备份校验失败。
- 出现读写错误、校验不符、脚本拒绝继续、驱动/设备状态异常。
- 怀疑 `/etc` 或 loader 处于损坏/未知状态，或已经卡住无法正常启动。

此时应保留现场和备份，不要继续重试或更换工具写入。严重时联系维修/服务模式恢复。

## 7. 临时停用、卸载与回滚

### 7.1 临时停用自动加载

用读卡器在 SD 的 `A7R3EXT\PERSIST\` 新建空文件 `DISABLE`（不要改槽和 `STATE.BIN`），
或：

```powershell
python -B persist\persist_sd_layout.py disable --sd X:\A7R3EXT\PERSIST
```

冷启动后 loader 会看到标记并停止加载 FL4/插件，但不会删除相机内的持久入口。删除该文件
（或 `enable`）后再冷启动可恢复，前提是原槽仍有效。停用/恢复本身应保留备份与供电。

### 7.2 恢复上一版 loader

仅在之前升级过、`/etc/A7R3PRE.PREV` 存在时可用。它**只恢复 loader**；如果旧 loader 使用
ABI 3，而 SD 仍是本包 ABI 2 槽，需要同时恢复升级前的整个 SD 槽备份：

```powershell
python -u host\oneclick_persist_a7r3a.py --restore-prev
```

脚本会先做全量备份；`--restore-prev` 需要输入确认并依赖 `/etc/A7R3PRE.PREV`。

### 7.3 完全移除相机端固化入口

在管理员 PowerShell、包根目录运行：

```powershell
python -u host\oneclick_persist_a7r3a.py --uninstall
```

它会先做全量备份，再移除本工具保留的 `/etc/ld.so.preload`、`/etc/ld.so.preload.NEW`、
`/etc/A7R3PRE.SO`、`/etc/A7R3PRE.PREV`、`/etc/A7R3PRE.PREV.NEW` 与
`/etc/A7R3PRE.NEW`，让相机回到原厂启动；不会格式化 SD，也不会删除照片/LUT/WAV。SD 上的 `PERSIST` 文件可能
保留，是否保留由你自己备份/处理；以后可重新主动固化。**卸载/回滚本身也会写 Flash，存在
同类断电风险，不是零风险操作。**

### 7.4 回滚规则

- 保留 `SLOT_A/B`、`PLUGIN_A/B`、`FL4_A/B`、`STATE.BIN` 和全量备份；不要在 `TRYING`
  或验证失败后急着覆盖。
- 当前脚本采用 A/B 槽：已有活动槽时会把新包写到另一槽，旧槽和 `STATE.BIN` 先保留作为
  回滚保险；新槽由下一次冷启动验证。
- 不要复制其它 ABI/其它版本的文件来“修复”槽；不要盲目删除清单。`recover --force` 不是
  修复手段，尤其不能在原 `TRYING` 槽仍是最高有效槽时使用。具体恢复以 6.3 和包内指南为准。
- 若需要回滚到旧版本，loader 与 SD 槽必须配套恢复（或使用 `--uninstall` 回到原厂启动），
  不能只恢复其中一边；恢复前仍先做完整备份。

## 8. 以后怎样升级

1. 下载与当前 V2 菜单版本配套的**同一个可选固化包版本**；确认其内置 addon/FL4/DMA 是
   你想要的 V2 ABI 2 组合。不要把本包替换成上游 ABI 3 包。
2. 保持相机供电，解压到新目录，完整阅读新包 README/指南。
3. 重复第 4 节流程：SD 使用另一槽和更高 seq，保留活动槽与 `STATE.BIN`；相机 `/etc`
   写前再次备份。若新包沿用同一个 ABI 2 loader，脚本检测到同版后不会写 `/etc`，只更新 SD；
   只有 loader 升级或修复时才会真正再写 Flash。
4. 冷启动验证成功后，loader 才会把新槽记为 `OK`。如果新槽失败，保留旧槽和现场。

**当前 V2.22fix 包是 `5675fd9c…` + `6b6c7564…` + 未变的 DMA/loader**，该载荷组合已于
2026-12-30 完成真冷启动（A 槽 `seq=9`）；本可选 ZIP 的安装器整套流程本轮未重新真机执行。
2026-12-29 的 V2.21 包 `97c1bb31…` + `6b6c7564…`、2026-12-28 的 `d89bde13…` 及 V2.20 的
`426be539…` + `1723b6bb…` 均为历史组合。升级不是“以后每个版本自动保证”的替代品；
请保留可恢复的旧槽、loader 备份和供电条件，核对新包哈希与验证记录后再更新，并继续遵守
A/B 槽与 `STATE=TRYING` 的恢复规则。

## 9. 高级参数速查

普通用户只用 `一键固化.cmd` 并手动输入 `AGREE`/`YES`。

| 参数 | 用途与风险 |
|---|---|
| `--dry-run` | 只检查、不写 SD、不改驱动；非交互时通常还需 `--yes`。检查后可停止。 |
| `--skip-camera --yes` | 只准备 SD，不连接相机、不改 USB 驱动；不安装 `/etc` 入口。 |
| `--sd X:\` | 明确只操作指定 SD 根目录；写错盘符风险由操作者承担。 |
| `--all-sd` | 同步全部相机 SD；适合双卡防选错，但会写多张卡。 |
| `--restore-prev` | 恢复 `/etc/A7R3PRE.PREV`；不恢复 SD，需匹配旧槽。 |
| `--uninstall` | 移除本工具的相机端 `/etc` 入口；先全量备份。 |
| `--plugin PATH` | 高级/自定义插件；仍检查 ELF 形状，但**不要用未经验证的插件**。 |
| `--yes` | 跳过确认提示，只供已读懂全部指南的自动化；普通用户**不要**使用。 |

`--yes` 只是跳过交互确认，不会降低断电/变砖风险，也不会绕过包哈希、ELF/ABI/冲突检查。

## 10. 它会写什么 / 不写什么

### 会写

- 相机 `/dev/nflasha10` 上的 `/etc/A7R3PRE.SO`、`/etc/ld.so.preload`；升级时可能使用
  `/etc/A7R3PRE.NEW`、`/etc/A7R3PRE.PREV` 及相关临时文件。实际写入前会做全量备份。
- SD 的 `A7R3EXT\PERSIST\` 槽文件、清单、状态与 `DISABLE`，以及
  `A7R3EXT\A7R3_DMA.KO`。已有不同内容的 DMA 会被拒绝覆盖。
- 经用户单独明确授权的 WBI 处理才会调用官方 `image_drop`，使 `/dev/nflasha5` 前 64 B
  变为全零；它不在 `nflasha10` 备份范围内。

### 不会由本脚本写入

- `nflashB0`、`nflashB1`、`nflasha5`、分区表、`/usr`、`/setting`。
- 不会调用 `erase`、`format`，不会格式化 SD，也不会删除其它照片、LUT、WAV。
- 不会安装手机端功能；手机 APK 不参与本流程。

## 11. 完成前的最终检查

- [ ] 我是主动选择高风险固化，而不是把纯 RAM 注入误当成固化。
- [ ] 已核对可选 ZIP 的 SHA-256，且在本地解压目录运行。
- [ ] 相机是 A7R3A fw 1.00，供电稳定，USB 直连。
- [ ] 已阅读并理解 `AGREE`/`YES` 的警告，已保留 `build\oneclick-backup-*`。
- [ ] 已核对 V2.22fix 包为 addon `5675fd9c…` + FL4 `6b6c7564…`，并理解该载荷组合已通过
  2026-12-30 真冷启动；V2.22fix 可选 ZIP 的安装器整套流程未重新真机重跑；历史
  `97c1bb31…`、`d89bde13…` 与 V2.20 组合不等于当前包。
- [ ] 已理解 aspect43 的 4:3 运行时切换/JPEG 单独拍摄、PTP RAW 实际拉帧/预览与手机端
  多层功能仍未在本次验收中宣称通过。
- [ ] 已知道怎样用 `DISABLE` 临时停用、用 `--restore-prev`/`--uninstall` 回滚，
  以及失败时不要反复断电/删槽；`TRYING` 时知道要先备份、用更高序号修复槽，再由
  `recover` 在安全条件下清除状态，不自行加 `--force`。

## 12. 参考

- [V2.22fix Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.22fix)
- [V2.22fix README](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/README.md)
- [风险与验证摘要 PERSIST-OPTIONAL.md](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/docs/PERSIST-OPTIONAL.md)
- [V2.22fix 移植与验证边界](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/docs/PORT-V34-WIP.md)
- [上游固化参考（`feat-r3a固化`，ABI 3；仅流程参考）](https://github.com/1219864497a-tech/A7R3A-expanded-menu/blob/feat-r3a%E5%9B%BA%E5%8C%96/docs/ONE-CLICK-PERSIST.md)
- 包内详细指南：`docs\ONE-CLICK-PERSIST.md`；实机操作与恢复手册：
  `docs\A7R3A-PERSIST-OPERATIONS.md`；历史实机证据：
  `docs\REAL-DEVICE-RESULT-20261228.md`；当前 V2.22fix 载荷记录：
  `docs\REAL-DEVICE-RESULT-20261230.md`；历史 V2.21 实机证据：
  `docs\REAL-DEVICE-RESULT-20261229.md`；许可与来源：`README.md`、`LICENSE-V2.md`、
  `NOTICE-V2.md`、`V2-BUNDLE-SHA256SUMS.txt`。

> 本指南只是操作说明，不构成对相机不损坏、数据不丢失或特定固件兼容性的保证。
> 如果你不理解某一步，停止操作，不要试错式刷写。
