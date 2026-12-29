# 可选固化包（默认不安装 · 高风险）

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

## 获取方式

可选固化包是 [V2.20 Release](https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/releases/tag/V2.20)
的独立附件，**不在**默认菜单源码 zip 内，也不会被默认一键注入或手机 APK 自动调用：

- `A7R3A-Persist-V2.20-Optional.zip`
- `A7R3A-Persist-V2.20-Optional-SHA256SUMS.txt`

归档为 15,842,146 B，SHA-256
`56025460b4fe8e91de40a806231136c9b4fb0b38215a4836e4ad6e42c30caa02`。
发布包经 CRC/内容检查，已在独立解压目录中通过 86 项离线测试与 SD `--dry-run`；
它不包含制作机的真实相机 Flash/WBI 备份、测试临时文件或安装日志。

包内包含 Windows 脚本、预置的 SD 卡 `A7R3EXT\PERSIST` 槽、ABI 2 持久 loader、V2.20
菜单/WB FL4/DMA、只读 `nflasha10` 备份 helper、完整风险与恢复指南以及离线测试。
真实相机的 Flash/WBI 备份、安装日志和测试临时文件属于制作机个人数据，**不进入发布包**。

## 版本与已经验证的范围

- 适用：**ILCE-7RM3A fw 1.00 / build `37161_01.2021032401`**，Windows 10/11，Python 3.8+。
  其它机型/固件不要使用。
- 当前随包插件：**`426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`**
  （2,275,400 B），与 V2.20 `dist/addon_lut.so` 相同；FL4 `1723b6bb…`、
  A7R3A DMA `263e6b77…` 也相同。
- **历史实机成功**：2026-12-28 在本机 A7R3A 完成固化，真冷启动后 V2 菜单出现，
  SD `STATE.BIN=OK`，日志有 `ARMED_RC=0`、`SDK_LUT_ABI=0x2`、`SDK_INSTALL_COMPLETE`、
  `SDK_WB_READY=0x1`。**那次使用的是较早的 `d89bde13…` 插件（2,265,592 B）。**
- **当前组合未真机复测**：包内 pin 后来经过 `1c1eeb23…`，现在为 V2.20 的
  `426be539…`；这两个后续 pin 只完成了离线测试和校验。已经成功的是固化方案/较早构建，
  不能写成当前 V2.20 插件组合已验收。
- 该方案使用 ABI 2 loader 变体（相对上游自动 loader 只改 5 个 ABI 常量字节），
  不能与上游默认 ABI 3 loader/FL4 混用。历史成功记录见可选固化包内的
  `docs/REAL-DEVICE-RESULT-20261228.md`（记录的是较早的 `d89bde13…` 插件）。
- **没有覆盖的验证项**：当前 426be 插件的固化冷启动、原生 4:3 + JPEG 修复、USB RAW
  延迟激活/实际拉帧、手机/PC 预览、相册删除确认弹窗修复、LPF 阻尼、LIRO、长期稳定性
  与异常断电恢复。V2.20 功能本身的边界见 [PORT-V34-WIP.md](PORT-V34-WIP.md)。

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

- **卡住/无菜单/`STATE=TRYING`**：先停手，不要反复拔电池、删槽、格式化 SD 或盲目
  `recover --force`；在 SD 的 `A7R3EXT\PERSIST\` 创建空文件 `DISABLE` 后冷启动进入原厂流程，
  并保留槽文件、`STATE.BIN`、`/tmp_bt/addon.log` 与
  `/tmp_bt/a7r3_persist_smoke_result.txt` 供诊断。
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

- Windows：V2.20 主 zip 内的 `一键注入.cmd`（纯 RAM，重新开机需再次注入）。
- Android：A7R3A Injector 2.0.1 APK（纯 RAM，不提供固化入口）。

这两条默认路径不运行任何 Flash 写入，也不读取/依赖可选固化包。测试可选固化包前请先
接受可能无法开机/变砖的风险。
