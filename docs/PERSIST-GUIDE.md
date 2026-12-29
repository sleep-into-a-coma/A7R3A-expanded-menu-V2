# A7R3A 可选固化指南（V2.20 / PC）

> 适用：**Sony ILCE-7RM3A（A7R3A），fw 1.00 / build `37161_01.2021032401`**  
> 环境：Windows 10/11 64 位、Python 3.8+、管理员权限  
> 配套菜单：**V2.20（上游 v3.4 移植版）**，可选固化包 `A7R3A-Persist-V2.20-Optional.zip`  
> 最后更新：2026-12-29

## 0. 先看结论

> ## ⚠️ 这是高风险的可选功能，默认不安装
>
> 本指南中的“固化”会修改**相机内部 Flash**，不是普通的纯 RAM 注入。
> 错误、机型/固件不匹配、与其它固化包混用、兼容性失败，或写入过程中断电，
> **都可能导致相机无法开机/变砖，严重时只能通过服务模式或维修恢复**。
> 自动备份不能保证恢复所有故障。
>
> **如果你不接受这种风险，请不要继续执行任何固化命令。**
> 直接用 V2.20 主 ZIP 的 `一键注入.cmd`，或 Android APK 2.0.1；两者都只做纯 RAM 注入，
> 不写 Flash，拔电池即恢复。

| 你的需求 | 应使用 |
|---|---|
| 偶尔使用拓展菜单，愿意每次开机后重新注入 | **默认纯 RAM 一键注入**，不要固化 |
| 希望每次冷启动自动出现拓展菜单，并已备份、能接受变砖风险 | 本指南的 PC 可选固化包 |
| 只有手机、没有 Windows 电脑 | 只用 Android APK 2.0.1；**手机端不支持固化** |
| 相机不是 A7R3A，或固件不是 fw 1.00 | **停止**，不要使用本指南 |

## 1. 先分清：已实测成功的是什么

这段很重要，避免把历史成功误认为当前每个文件都已经验收。

### 已经实测成功的记录

- 2026-12-28 在本机 ILCE-7RM3A 上完成过一次固化，并做了真冷启动验证。
- 真冷启动后第 7 类“拓展菜单”出现；SD 状态为 `STATE.BIN=OK slot=A seq=1`。
- 相机侧日志确认：`ARMED_RC=0`、`SDK_LUT_ABI=0x2`、`SDK_INSTALL_COMPLETE`、
  `SDK_WB_READY=0x1`。
- **这次真机验证使用的插件是 `d89bde13…`，大小 2,265,592 B。**

### 当前 V2.20 包的状态

- 当前可选包内固定的插件是 V2.20 发布 addon
  **`426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`**
  （2,275,400 B），与 V2.20 `dist/addon_lut.so` 相同。
- FL4 `1723b6bb…`、A7R3A DMA `263e6b77…`、ABI 2 loader 变体 `ffaabdd…`
  与历史验证时保持同一套；包内 `SD_CARD` 槽 A 已按新 addon 重新生成。
- **当前 V2.20 插件的固化组合尚未在真实相机上重新固化/冷启动验收。**
  它只通过了离线校验，不是“已经真机验证”。历史成功证明的是固化方案和较早构建。
- 本次打包没有写入任何真实相机、真实 SD 卡，也没有运行真实相机备份工具。

已完成的离线验证：86 项持久化/SD 布局/安全测试、独立解压后的同套测试、
`--dry-run`、归档 CRC 与载荷 SHA-256 核对。它们不能替代真机冷启动。

## 2. 获取、版本与校验

### 文件位置

从 [V2.20 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.20)
单独下载以下两个文件：

- `A7R3A-Persist-V2.20-Optional.zip`
- `A7R3A-Persist-V2.20-Optional-SHA256SUMS.txt`

文件信息：

| 项 | 值 |
|---|---|
| 可选固化 ZIP 大小 | 15,842,146 B |
| 可选固化 ZIP SHA-256 | `56025460b4fe8e91de40a806231136c9b4fb0b38215a4836e4ad6e42c30caa02` |
| 内置菜单 addon | `426be5390eefa211dda1ddf140c38dd84e491570cca53600b10a3fe43ae8c6`（2,275,400 B） |
| 内置 WB FL4 | `1723b6bb0b4433b6cbcab86c62e08ed0c9d6be9254a78c7217a468f3dbffe02e`（50,192 B） |
| 内置 A7R3A DMA | `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`（10,512 B） |
| ABI 2 loader 变体 | `ffaabddac0bdc663e4a326c7e6858d3e461fdc38242db5355517840500ea8741`（225,952 B） |

> FL4 与 DMA 的完整校验值以包内 `prebuilt\oneclick-v2-a7r3a-20261228\SHA256SUMS.txt`、
> `SD_CARD-SHA256SUMS.txt` 和 `V2-BUNDLE-SHA256SUMS.txt` 为准。
> 目录名中的 `20261228` 是历史命名，当前内容已更新为 V2.20 产物。

### 校验下载

在下载目录打开 PowerShell，执行：

```powershell
Get-FileHash .\A7R3A-Persist-V2.20-Optional.zip -Algorithm SHA256
Get-Content .\A7R3A-Persist-V2.20-Optional-SHA256SUMS.txt
```

PowerShell 输出的哈希应与校验文件及上表的
`56025460b4fe8e91de40a806231136c9b4fb0b38215a4836e4ad6e42c30caa02` 完全一致
（大小写不敏感）。**不一致就不要解压运行。**

### 不要混用的包

- 本包固定要求 V2 的 **ABI 2** loader/FL4；上游默认 ABI 3 固化包不能与本包混用。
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

## 5. 冷启动后怎么确认成功

### 5.1 菜单验证

`MENU` 第 7 个大类出现“拓展菜单”即成功；进入确认能看到 V2.20 的功能页面即可。
请同时检查前一小节提到的 `STATE.BIN=OK`（下面）。

### 5.2 SD 状态验证

把 SD 插回电脑或让相机以读卡器模式连接，在解压目录运行：

```powershell
python -B persist\persist_sd_layout.py show --sd X:\A7R3EXT\PERSIST
```

把 `X:` 换成实际卡符。成功冷启动后应看到有效槽和 `OK` 状态；首次安装时通常为
`slot=A, seq=1`，从旧版升级时新的非活动槽需要一次成功冷启动验证后才会转正。

### 5.3 相机只读日志（可选）

历史成功日志包含以下标记：

```text
ARMED_RC=0
SDK_LUT_ABI=0x2
SDK_WB_READY=0x1
SDK_INSTALL_COMPLETE
```

这些是历史 `d89bde13…` 构建的证据，不是当前 V2.20 `426be539…` 组合已经实测的证明。
如果当前组合未出现菜单，按下一节停止并排查；不要靠反复删文件重试。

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

### 6.3 `STATE.BIN` 停在 `TRYING` 或槽验证失败

- 不要继续写新槽或删除现有文件；先保留整个 `A7R3EXT\PERSIST` 目录。
- 在 SD 的 `A7R3EXT\PERSIST\` 建空文件 `DISABLE`，让下次冷启动先进入原厂流程，
  再按包内 `docs\ONE-CLICK-PERSIST.md` 的只读诊断与恢复步骤处理。
- 失败槽可能是更高序号；盲目 `recover --force` 可能覆盖旧健康记录。没有明确证据前不要做。

### 6.4 USB 驱动/退出码异常

- 脚本最后会还原 Windows 相机驱动；若驱动还原失败（常见退出码 70），在管理员 PowerShell、
  包根目录运行：

  ```powershell
  python -u host\win_usb_driver.py restore
  ```

- 如果相机停在 `0x0336` 服务模式且无驱动绑定，不要反复重试；按包内指南执行还原，必要时
  拔 USB、关机、拔电池 10 秒后开机回到正常大容量存储（A7R3A 的 USB MSC 设备 ID 为
  `054C:0D99`，PC Remote 模式为 `054C:0D9B`；以系统实际显示为准）。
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
- 不要复制其它 ABI/其它版本的文件来“修复”槽；不要盲目删除清单。具体恢复以包内指南为准。

## 8. 以后怎样升级

1. 下载与当前 V2 菜单版本配套的**同一个可选固化包版本**；确认其内置 addon/FL4/DMA 是
   你想要的 V2 ABI 2 组合。不要把本包替换成上游 ABI 3 包。
2. 保持相机供电，解压到新目录，完整阅读新包 README/指南。
3. 重复第 4 节流程：SD 使用另一槽和更高 seq，保留活动槽与 `STATE.BIN`；相机 `/etc`
   写前再次备份。
4. 冷启动验证成功后，loader 才会把新槽记为 `OK`。如果新槽失败，保留旧槽和现场。

**本次当前 V2.20 `426be539…` 组合尚未真机测试**；升级也不是“已验收”的自动保证，
请自己保留可恢复的旧槽、loader 备份和供电条件。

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
- [ ] 已理解当前 V2.20 `426be539…` 固化组合尚未真机验证；历史成功仅针对
  `d89bde13…`。
- [ ] 已知道怎样用 `DISABLE` 临时停用、用 `--restore-prev`/`--uninstall` 回滚，
  以及失败时不要反复断电/删槽。

## 12. 参考

- [V2.20 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.20)
- [V2.20 README](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/README.md)
- [风险与验证摘要 PERSIST-OPTIONAL.md](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/docs/PERSIST-OPTIONAL.md)
- [V2.20 移植与验证边界](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/blob/main/docs/PORT-V34-WIP.md)
- 包内详细指南：`docs\ONE-CLICK-PERSIST.md`；历史实机证据：
  `docs\REAL-DEVICE-RESULT-20261228.md`；许可与来源：`README.md`、`LICENSE-V2.md`、
  `NOTICE-V2.md`、`V2-BUNDLE-SHA256SUMS.txt`。

> 本指南只是操作说明，不构成对相机不损坏、数据不丢失或特定固件兼容性的保证。
> 如果你不理解某一步，停止操作，不要试错式刷写。
