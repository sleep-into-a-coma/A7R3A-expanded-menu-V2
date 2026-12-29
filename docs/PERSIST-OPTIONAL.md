# 可选固化包（默认不安装 · 高风险）

> **版本范围（2026-12-30）**：本文档记录的是 **V2.21 历史可选固化包**
> `A7R3A-Persist-V2.21-Optional.zip`（包内 addon `97c1bb31…`）。V2.22 本次只同步主仓库
> 与相机 SD 卡，**未重新打包 V2.22 可选固化 ZIP**；当前纯 RAM 正式 addon 为
> `5675fd9c…`（2,434,076 B）。下文 V2.21 固化冷启动证据均属历史，不代表 V2.22 clean
> 二进制已经过新的固化包冷启动验收。

> **先读危险警告**
>
> 固化会修改相机内部 Flash（`nflasha10` 上的 `/etc/A7R3PRE.SO` 与
> `/etc/ld.so.preload`）；干净相机还可能需要另行授权，用官方接口失效
> `/dev/nflasha5` 的 WBI 休眠快照。**写错、机型/固件不匹配、兼容性失败、
> 或写入过程中断电，都可能导致相机无法开机/变砖，严重时只能通过服务模式或维修恢复。**
> 脚本会先做只读全量备份，但备份不能保证恢复所有故障。
>
> 不能接受上述风险的用户请**不要下载或运行固化包**。默认的 Windows `一键注入.cmd`
> 与手机 APK 仍然只做纯 RAM 注入：不写 Flash，拔电池即恢复。

**逐步操作请看专门指南：[PERSIST-GUIDE.md](PERSIST-GUIDE.md)。** 本文是风险与验证边界摘要。

> **2026-12-29 V2.21 验收结果（最新）**：V2.21 可选包包含 FL4 `6b6c7564…`（健康门竞态
> 修复 + WB LPF 阻尼）与 addon `97c1bb31…`（aspect43 启动守卫）。本机 ILCE-7RM3A 已用该
> 组合完成真冷启动：`STATE.BIN=OK slot=B seq=3`、`ARMED_RC=0`、`FL4_STEP=8`、
> `SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、`SDK_INSTALL_COMPLETE`、无 `SDK_FAULT`，
> 日志同时到达 `BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`。用户真机
> 复测通过。2026-12-29 早期的旧 FL4 健康门失败（`ARMED_RC=13`）与旧 addon aspect43
> 启动崩溃（`ARMED_RC=12`）均已由本次组合修复；现场处理与恢复步骤见
> [PERSIST-GUIDE.md 第 6.3 节](PERSIST-GUIDE.md#63-statebin-停在-trying-或槽验证失败)。

## 获取方式

可选固化包是 [V2.21 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.21)
的独立附件，**不在**默认菜单源码 zip 内，也不会被默认一键注入或手机 APK 自动调用：

- `A7R3A-Persist-V2.21-Optional.zip`
- `A7R3A-Persist-V2.21-Optional-SHA256SUMS.txt`

归档为 15,850,716 B，SHA-256
`c1c9c781de0191cb89e55b5349e743cdc22b90503334cdfa78b6a52b40558f42`。
发布包经 CRC/内容检查，已在独立解压目录中通过 86 项离线测试与 SD `--dry-run`；
它不包含制作机的真实相机 Flash/WBI 备份、测试临时文件或安装日志。

包内包含 Windows 脚本、预置的 SD 卡 `A7R3EXT\PERSIST` 槽、ABI 2 持久 loader、V2.21
菜单/WB FL4/DMA、只读 `nflasha10` 备份 helper、完整风险与恢复指南以及离线测试。
真实相机的 Flash/WBI 备份、安装日志和测试临时文件属于制作机个人数据，**不进入发布包**。

## 版本与已经验证的范围

- 适用：**ILCE-7RM3A fw 1.00 / build `37161_01.2021032401`**，Windows 10/11，Python 3.8+。
  其它机型/固件不要使用。
- **V2.21 历史包内插件**：addon
  **`97c1bb313af6ff8774ef59bdf0fa7cc29cad1f781ed057129c5e21783b9179b7`**
  （2,275,612 B），与 V2.21 `dist/addon_lut.so` 相同；FL4
  **`6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`**
  （50,944 B）；DMA `263e6b77…`（10,512 B）与 ABI 2 loader `ffaabdd…` 不变。
- **V2.21 历史实机成功（2026-12-29）**：真冷启动后 V2 菜单出现，SD
  `STATE.BIN=OK slot=B seq=3`，日志有 `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、
  `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、`SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、
  `SDK_INSTALL_COMPLETE`、`SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、
  `HOOK_OK`，无 `SDK_FAULT`。用户真机复测通过。
- **历史实机成功**：2026-12-28 使用较早的 `d89bde13…`（2,265,592 B）插件，SD
  `STATE.BIN=OK slot=A seq=1`；其边界仍以
  `docs/REAL-DEVICE-RESULT-20261228.md` 为准。中间组合 `1c1eeb23…`、V2.20 `426be539…`
  与旧 FL4 `1723b6bb…` 保留为历史记录。
- **2026-12-29 两次启动失败的修复**：旧 FL4 在 WB 扩展周期查询时与 loader 健康重探争锁，
  可能返回 `EBUSY` 并使启动以 `ARMED_RC=13` 留下 `STATE=TRYING`；旧 addon 在配置含
  `aspect43=0` 时重复执行启动早期关闭路径，导致 SIGSEGV（`ARMED_RC=12`、`SDK_FAULT=0xb`）。
  V2.21 以健康探针无阻塞修正与 aspect43 状态一致 no-op 守卫修复，并已随本次冷启动验证。
- 该方案使用 ABI 2 loader 变体（相对上游自动 loader 只改 5 个 ABI 常量字节），
  不能与上游默认 ABI 3 loader/FL4 混用。历史成功记录见可选固化包内的
  `docs/REAL-DEVICE-RESULT-20261228.md`（记录的是较早的 `d89bde13…` 插件）。
- **本次没有宣称的验证项**：本次日志只有 `SDK_ASPECT43_NOOP=0`，没有真正开启/关闭 4:3 的
  `SET=1` 记录，4:3 运行时重建/3:2 回退与 JPEG 单独拍摄修复尚未单独真机复测；LPF 阻尼已由
  用户真机复测通过，但日志不记录各档视觉差异；USB RAW 修复日志到 `BURST15_OK`/`HOOK_OK`，
  实际拉帧、手机/PC 预览与传输仍无成功验收记录；相册删除确认弹窗、手机端 UI/更新/资源、
  LIRO、长期稳定性与异常断电恢复未在本次逐项验收。V2.21 功能本身的边界见
  [PORT-V34-WIP.md](PORT-V34-WIP.md)。

## 它会写什么

- 相机：`/etc/A7R3PRE.SO`、`/etc/ld.so.preload`（升级/修复时使用 `.NEW`、`.PREV`
  回滚文件），写前先做 `/dev/nflasha10` 全量备份并校验。
- SD：`A7R3EXT\PERSIST` 的 A/B 槽、清单、状态与 `DISABLE`，以及
  `A7R3EXT\A7R3_DMA.KO`；已有不同的 DMA 会拒绝覆盖。
- 不触碰 `nflashB0/B1`、`nflasha5`、分区表、`/usr`、`/setting`，不格式化 SD。
- WBI 失效是**单独且需再次明确授权**的步骤，通过官方 `/sys/power/image_drop` 进行，
  不 raw 写 `/dev/nflasha5`；但它不在 `nflasha10` 备份可恢复范围内。

## 使用前的硬性要求

1. 确认相机确为 A7R3A fw 1.00，电量 50% 以上或使用假电池供电，USB 数据线直连，
   安装过程中不要断开 USB 或断电。
2. 解压完整包，先读包内 `README.md` 与 `docs\ONE-CLICK-PERSIST.md`，确认备份位置和至少
   一种回滚方式。
3. 双击 `一键固化.cmd` 后，脚本显示 **“无法启动/变砖”** 风险并再次要求输入 `AGREE`；
   实际写 SD 和写相机 `/etc` 前还会要求分别输入 `YES`。不同意就关闭窗口。
4. 首次写入前保留全量 `nflasha10` 备份；双 SD 卡用户注意活动槽可能在另一张卡上。
   干净相机若仍是 WBI 快照启动，需按指南单独授权失效快照，否则可能“拔电池后仍无菜单”。
5. `.cmd` 会申请管理员权限。不要在没有读完说明、没有备份或供电不稳时运行。

## 失败、停用与卸载

- **卡住/无菜单/`STATE=TRYING`**：先停手，不要反复拔电池、删槽、格式化 SD 或使用
  `recover --force`。先完整备份 `A7R3EXT\PERSIST`，保留槽文件、`STATE.BIN`、
  `/tmp_bt/addon.log` 与 `/tmp_bt/a7r3_persist_smoke_result.txt` 供诊断；需要先稳定启动时
  可用 `DISABLE` 冷启动进入原厂流程。受控恢复原则：**先写入严格更高序号的有效修复槽，
  再运行不带 `--force` 的 `recover`；如果原失败槽仍是最高有效槽，`recover` 会拒绝，这是
  保护，不要绕过。** 公开包在用旧 FL4 时的已知健康门现场与完整命令见
  [PERSIST-GUIDE.md 第 6.3 节](PERSIST-GUIDE.md#63-statebin-停在-trying-或槽验证失败)；
  不要只用一键脚本或手工删除 `STATE.BIN` 来替代该流程。
- **卸载/回滚**（管理员 PowerShell，运行前仍会全量备份）：

  ```powershell
  python -u host\oneclick_persist_a7r3a.py --restore-prev
  python -u host\oneclick_persist_a7r3a.py --uninstall
  ```

  `--restore-prev` 只恢复上一版 loader，需同时有匹配的旧 SD 槽；回到原厂启动用
  `--uninstall`。具体边界、双卡与恢复步骤以包内 `docs\ONE-CLICK-PERSIST.md` 为准。
- 驱动/挂载异常时不要强行重试。保留现场和日志；如果相机无法正常启动，应停止继续写
  并寻求服务模式恢复/维修。

## 默认方式仍然是纯 RAM

如果只是日常使用、不想承担不可逆风险，请使用：

- Windows：V2.21 主 zip 内的 `一键注入.cmd`（纯 RAM，重新开机需再次注入）。
- Android：A7R3A Injector 2.0.2 APK（纯 RAM，不提供固化入口）。

这两条默认路径不运行任何 Flash 写入，也不读取/依赖可选固化包。测试可选固化包前请先
接受可能无法开机/变砖的风险。

## 参考

- [上游固化指南（`feat-r3a固化` 的 ONE-CLICK-PERSIST.md）](https://github.com/1219864497a-tech/A7R3A-expanded-menu/blob/feat-r3a%E5%9B%BA%E5%8C%96/docs/ONE-CLICK-PERSIST.md)：
  流程与风险顺序参考；上游默认是 **ABI 3**，产物、哈希和 loader 不能与本包 ABI 2 混用。
- [V2 可选固化指南（本仓库）](PERSIST-GUIDE.md)：包含 2026-12-29 的 V2.21 验收记录、
  `ARMED_RC=13` / `ARMED_RC=12` 历史失败现场与安全恢复步骤。
