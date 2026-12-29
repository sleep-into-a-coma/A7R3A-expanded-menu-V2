# 可选固化包（默认不安装 · 高风险）

> **版本范围（2026-12-30）**：当前附件是 **V2.22fix** 可选固化包
> `A7R3A-Persist-V2.22fix-Optional.zip`，包内 addon 为最终 clean 构建
> `5675fd9c…`（2,434,076 B），FL4 `6b6c7564…`、DMA `263e6b77…` 与 ABI 2 loader
> `ffaabdd…` 未变。该 ZIP 已重建并通过离线校验；**其安装器整套流程本轮未重新真机执行**。
> 2026-12-30 验证的是同一最终 clean addon + FL4 + loader 的真实持久化槽冷启动；详见下文。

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

> **2026-12-30 最终 clean 载荷冷启动**：本机 ILCE-7RM3A 以 clean addon `5675fd9c…`
> + FL4 `6b6c7564…` + ABI 2 loader 从 A 槽 `seq=9` 完成真冷启动：
> `STATE.BIN=OK slot=A seq=9`、`ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、
> `SDK_INSTALL_COMPLETE`、无 `SDK_FAULT`、`LIRO_HOOKED=0x2`、`LIRO_MODE=0x8`、
> `LIRO_MENU=0`、`SDK_STAPLE_READY=0x10000`、`SDK_STAPLE_SET=0x1`。
> LIRO 开启/关闭不卡死由用户在同日预清理测试构建 `6e10b446…` 上实际确认，日志命中
> `DEFER → WAIT_MENU → SETTLE → TRY=0x1 → DONE=0x1`；最终 clean 构建移除了未参与该
> 路径的 C1 探针并通过冷启动。**这不是 V2.22fix 可选 ZIP 安装器整套流程的真机验收。**

## 获取方式

可选固化包是 [V2.22fix Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.22fix)
的独立附件，**不在**默认菜单源码 zip 内，也不会被默认一键注入或手机 APK 自动调用：

- `A7R3A-Persist-V2.22fix-Optional.zip`
- `A7R3A-Persist-V2.22fix-Optional-SHA256SUMS.txt`

归档为 15,969,473 B，SHA-256
`15f4c32a6e4babd27ed2020d36bd19698077574b7d6960b6344c1ff4436e642a`。
发布包经 CRC/内容检查，通过 86 项离线测试（45 项因制作机无 Zig 编译器按既有条件跳过）。
它不包含制作机的真实相机 Flash/WBI 备份、测试临时文件或安装日志。

包内包含 Windows 脚本、预置的 SD 卡 `A7R3EXT\PERSIST` 槽（A/`seq=1`）、ABI 2 持久
loader、V2.22fix 最终 clean 菜单 addon、未变的 WB FL4/DMA、只读 `nflasha10` 备份
helper、完整风险与恢复指南以及离线测试。真实相机的 Flash/WBI 备份、安装日志和测试
临时文件属于制作机个人数据，**不进入发布包**。

## 版本与已经验证的范围

- 适用：**ILCE-7RM3A fw 1.00 / build `37161_01.2021032401`**，Windows 10/11，Python 3.8+。
  其它机型/固件不要使用。
- **V2.22fix 当前包内插件**：addon
  **`5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`**
  （2,434,076 B），与 V2.22fix `dist/addon_lut.so` 相同；FL4
  **`6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`**
  （50,944 B）；DMA `263e6b77…`（10,512 B）与 ABI 2 loader `ffaabdd…`（225,952 B）
  未变。
- **V2.22fix 载荷实机冷启动（2026-12-30）**：见上方日志。它验证最终载荷组合的真实启动，
  不验证新可选 ZIP 的安装器整套流程；安装器、槽规划与打包由离线测试覆盖。
- **历史完整安装流程（V2.21，2026-12-29）**：`A7R3A-Persist-V2.21-Optional.zip`
  以 addon `97c1bb31…` + FL4 `6b6c7564…` 完成真冷启动，SD
  `STATE.BIN=OK slot=B seq=3`，日志有 `ARMED_RC=0`、`FL4_STEP=8`、`FL4_RC=0`、
  `SDK_LUT_ABI=0x2`、`SDK_WB_READY=0x1`、`SDK_ASPECT43_NOOP=0`、`SDK_CFG_LOAD=0x57`、
  `SDK_INSTALL_COMPLETE`、`SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、
  `HOOK_OK`，无 `SDK_FAULT`。用户真机复测通过。更早的 2026-12-28 使用
  `d89bde13…`（2,265,592 B）完成冷启动，`STATE.BIN=OK slot=A seq=1`。这些是历史证据，
  不应冒充 V2.22fix 安装器的真机验收。
- **历史启动失败修复（现仍继承）**：旧 FL4 在 WB 扩展周期查询时与 loader 健康重探争锁，
  可能返回 `EBUSY` 并使启动以 `ARMED_RC=13` 留下 `STATE=TRYING`；旧 addon 在配置含
  `aspect43=0` 时重复执行启动早期关闭路径，导致 SIGSEGV（`ARMED_RC=12`、`SDK_FAULT=0xb`）。
  V2.21 以健康探针无阻塞修正与 aspect43 状态一致 no-op 守卫修复，并已随其冷启动验证。
- 该方案使用 ABI 2 loader 变体（相对上游自动 loader 只改 5 个 ABI 常量字节），
  不能与上游默认 ABI 3 loader/FL4 混用。
- **本轮没有宣称的验证项**：真正开启/关闭 4:3 的 `SET=1` 运行时重建与 3:2 回退、
  JPEG 单独拍摄修复、LIRO 外闪识别在完整拍摄流程中的影响、STAPLE 置灰竞态、实际 USB RAW
  拉帧/手机预览/PC 传输、相册删除确认弹窗、手机端 UI/更新/资源、长期稳定性与异常断电恢复，
  仍需按场景单独验收。2026-12-30 的 clean 构建只做了启动确认，未再次逐项切换 LIRO 开关。
  功能本身的边界见 [PORT-V34-WIP.md](PORT-V34-WIP.md) 与
  [V2.22fix-RELEASE.md](V2.22fix-RELEASE.md)。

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
  保护，不要绕过。** 旧 FL4/旧 addon 的已知健康门现场与完整命令见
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

- Windows：V2.22fix 主 zip 内的 `一键注入.cmd`（纯 RAM，重新开机需再次注入）。
- Android：A7R3A Injector 2.0.2fix APK（纯 RAM，不提供固化入口）。

这两条默认路径不运行任何 Flash 写入，也不读取/依赖可选固化包。测试可选固化包前请先
接受可能无法开机/变砖的风险。

## 参考

- [上游固化指南（`feat-r3a固化` 的 ONE-CLICK-PERSIST.md）](https://github.com/1219864497a-tech/A7R3A-expanded-menu/blob/feat-r3a%E5%9B%BA%E5%8C%96/docs/ONE-CLICK-PERSIST.md)：
  流程与风险顺序参考；上游默认是 **ABI 3**，产物、哈希和 loader 不能与本包 ABI 2 混用。
- [V2 可选固化指南（本仓库）](PERSIST-GUIDE.md)：包含 V2.22fix 载荷冷启动、V2.21 历史
  安装记录、`ARMED_RC=13` / `ARMED_RC=12` 历史失败现场与安全恢复步骤。
- 2026-12-30 V2.22fix 载荷冷启动记录见可选固化包内的
  `docs\REAL-DEVICE-RESULT-20261230.md`；本仓库配套的详细发布记录见
  [V2.22fix-RELEASE.md](V2.22fix-RELEASE.md)。
