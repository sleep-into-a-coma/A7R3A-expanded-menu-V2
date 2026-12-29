# PTP RAW（USB RAW 直出）A7R3A 移植记录

状态：相机端注入测试通过（`armed=1`）；PC 端/手机端实际 RAW 传输尚待验证。

> **2026-12-30 / V2.22fix 状态**：`dist/addon_lut.so` 的 USB RAW 菜单不再置灰，PTP 库尚未加载时
> 也可先开启（`ON_PENDING_LIBS`），切到 PC Remote 加载 `libInfraUsbCmn.so`/`libptp.so` 后由
> `ptp_raw_tick` 自动完成 DMA/hooks 激活；`ptp_raw=1` 配置也可预恢复。2026-12-29 固化冷启动
> 日志已记录 `SDK_PTP_RAW=BURST15_OK`、`LIBS_READY`、`SDK_KMOD_DMA=LOADED`、`HOOK_OK`；
> **实际拍照后拉帧、手机预览与 PC 传输仍无成功验收记录**。V2.22fix 当前 addon `5675fd9c…`
> （2,434,076 B）恢复 LIRO 并包含关闭安全路径、STAPLE 与 aspect43 更新；FL4 `6b6c7564…`
> 与 DMA 未变。手机 APK 已重建为 **2.0.2fix**（versionCode 19，1,543,374 B，
> SHA-256 `02d30111…ecbd`），内置同一 clean addon `5675fd9c…`、FL4、DMA 与 loader；
> 离线签名/载荷校验通过，未新增手机真机验收。2.0.0 及以上仍可通过 Git
> `update/manifest.json` 取得当前载荷。

## 发布产物（当前 V2.22fix）

- addon（当前 dist 与 Git manifest）：`dist\addon_lut.so`，2,434,076 B，SHA-256
  `5675fd9c1036c4f45c61df6442906a772e87d7146cbdf26c0010dbf894b00c39`。
- WB FL4：`prebuilt\a7r3_fl4_r3a.ko` / `dist\a7r3_fl4_r3a.ko`，50,944 B，SHA-256
  `6b6c7564a1d8e10b1197cfcc071b0dcad75d7ebeb8ff5c5157f386beab71fc32`。
- DMA：`prebuilt\a7r3_dma.ko`（A7R3A 适配版，见下），10,512 B，SHA-256
  `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`（不变）。
- PC GUI：`dist\A7R3_PTP_Raw_GUI.exe`（上游 v3.4 release 官方资产，SHA-256 `d62602a7…`；不变）。
- 手机 APK（2.0.2fix，当前发布）：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.2fix.apk`，
  1,543,374 B，SHA-256
  `02d30111a1c35c10a6e9f5d68484033fe0a553c6f4fd4395db45d9ea78f7ecbd`（见下）。
- `update/manifest.json`：`20261230-v222fix-5675fd9c`，`menu_version=V2.22fix`，提供
  V2.22fix addon、未变的 FL4/DMA，与 2.0.2fix APK 内置载荷一致。

### V2.20 及更早历史产物

- addon（已实机注入验证）：`build\v34-ptp1\addon_lut.so`，2,265,772 B，SHA-256
  `6e18c5e7503067b55cc49ac9bf99e5d2c2261c101f34710267f284a2eb373c0b`。
- addon（1.3.2 旧内置；= v34-ptp1 + `/tmp_bt` DMA fallback，无健康标记）：
  `build\v34-ptp2\addon_lut.so`，2,266,664 B，SHA-256
  `2dc26eac556e7acb9644bd498a82d657af7aa1fd2c1916de11fcf9ef535598e4`。
- addon（上一版实机固化验证）：`d89bde13…`，2,265,592 B，SHA-256
  `d89bde138fed710248a346d5079439c8fb5d71a0bf0ed3be3971f2cc24ad99d2`。
- addon（手机 2.0.0 内置；USB RAW 不置灰/延迟激活 + 删除弹窗修复 + 健康标记）：
  `1c1eeb23…`，2,267,608 B，SHA-256
  `1c1eeb23e3aa2ac9e335b6ba242c7d9dfa2c04ceab695b31a0c0666be3fdfb3a`。
- addon（V2.20 历史 dist 与 Git manifest；上一行 + aspect43 JPEG 缓存重建/回退修复，issue #1）：
  `dist\addon_lut.so`，2,275,400 B，SHA-256
  `426be5390eefa211dda1ddf140c38dd84eae491570cca53600b10a3fe43ae8c6`。
- WB FL4：`prebuilt\a7r3_fl4_r3a.ko`，SHA-256
  `1723b6bb0b4433b6cbcab86c62e08ed0c9d6be9254a78c7217a468f3dbffe02e`。
- DMA：`prebuilt\a7r3_dma.ko`（A7R3A 适配版，见下），10,512 B，SHA-256
  `263e6b77dd5491ff0a5f704045c3b4e21fe97ca2183ced8711f27ffd65996e7d`。
- PC GUI：`dist\A7R3_PTP_Raw_GUI.exe`（上游 v3.4 release 官方资产）。
- 手机 APK（2.0.1，V2.20 历史发布）：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.1.apk`，
  1,486,030 B，SHA-256
  `29a809dfe17b226429d58c0288d1f06324c46fff4ab8ac4c2d08e004573d9966`（见下）。
- 手机 APK（2.0.0，历史发布）：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.0.apk`，
  1,481,934 B，SHA-256
  `d1bda4f6c42994d528a9bfe6e70b62704bd35239a5cdc32d966c18c1144033c4`。

`build.ps1` 当前：`A7R3_FEAT_LIRO=1`、`A7R3_FEAT_WB_EXT=1`、`A7R3_FEAT_PTP_RAW=1`，
模块列表含 `a7r3_ptp_raw.c`；旧的 `local/modules/a7r3_kmod.c` FL4 stub 覆盖已移除
（历史提交里保留原文件），改用 vendor v3.4 的加载器（主机已加载 FL4 时
`ensure_fl4` 返回 1）。

## A7R3A 代码/库确认

- `libInfraUsbCmn.so`：`remotepc_desc_tbl` 0x1AD38（与 R3 相同）。
- `libptp.so` PTPT 导入槽：`get_buffer=0x27B8C`、`close=0x27ED8`、
  `recv_data=0x27FDC`、`send_data=0x27FEC`（与 R3 相同）。
- `libInfraPtpControl.so`：`close=0x2E21`、`get_buffer=0x2E59`、
  `send_data=0x2ED1`、`recv_data=0x2F21`（与 R3 相同）。
- 因此 `vendor/upstream-src/modules/a7r3_ptp_raw.c` 的库偏移原样保留。
- 缺失的 `a7r3_dma_abi.h` 重建在 `local/modules/a7r3_dma_abi.h`（包含
  0x814 字节 slots 结构、COPY `0xC0144101`、SLOTS `0x88144102`、
  FRAME_BYTES 42,560,000、SLOT_STRIDE 0x02A00000）；ptp_raw 源码 include 改为
  本地头。`struct slots_info` 从 `a7r3_dma.ko` 反汇编核对：
  write_seq, armed, last_pa, last_bytes, count + 128×16 B ring。

## A7R3A DMA ko 适配（slot tracking）

上游预编译 `a7r3_dma.ko`（10,512 B）直接加载能通过 dma330 prologue 检查，但
`do_arm_stop` 里的 CamAif vtable 地址/函数仍为 R3 的值，dmesg 报
`burst slot tracking NOT armed (vtable mismatch)`、`armed=0`。

用 A7R3A `av-cam.bin` 的 RTTI 找到 `Camera::CamCore::CamAif`：

- typeinfo 名称 `0x63EF8C8E` → typeinfo `0x646DF500` → vtable `0x646AB6A8`。
- vtable 中有一对相邻、间隔 0x2A 的 Enable/Disable：槽
  `0x646AB6B8 → 0x63CC87BF`、`0x646AB6BC → 0x63CC87E9`。
- R3 硬编码值（`0x64690A78 → 0x63CB693B / 0x63CB6965`，cache line
  `0x64690A60`）正好也是 CamAif Enable/Disable 形制；`a7r3_dma.ko` 的
  `a7r3_track_camaif_en_c` 以 r0 为对象指针并检查 `[r0+0x20]==9`，与其一致。

因此对 `.text` 中 5 个常量做补丁（文件偏移 = `.text` 偏移 + 0x34）：

| `.text` 偏移 | R3 值 | A7R3A 值 | 用途 |
|---:|---:|---:|---|
| 0x133C | 0x63CB693B | 0x63CC87BF | do_arm_stop 校验 Enable |
| 0x1340 | 0x64690A78 | 0x646AB6B8 | 两槽地址 |
| 0x134C | 0x64690A60 | 0x646AB6A0 | 32 B cache line MVA |
| 0x1380 | 0x63CB693B | 0x63CC87BF | tramp_camaif_en 返回原函数 |
| 0x1384 | 0x63CB6965 | 0x63CC87E9 | tramp_camaif_dis 返回原函数 |

原始 R3 版为上游 v3.4 release 的 `a7r3_dma.ko`（SHA-256
`509616becf13c3ae17f609e8c7899ee8a5f1294f5874c44f1288e6bce4e61840`），本地备份
已移出仓库；A7R3A 版 `prebuilt\a7r3_dma.ko` 已写入此补丁并放到 SD
`A7R3EXT\A7R3_DMA.KO`。
`local/modules/a7r3_dma_abi.h` 注释中没有把 R3 的 0x63CB… 误当成 dma330 地址
（那两组数是 CamAif，和 dma330_ioctl 只是数字上无关）。

## 已实测的日志

注入（v34-ptp1，WB+PTP_RAW）：
`SDK_WB_READY=1`、`SDK_PTP_RAW=READY`、`SDK_KMOD=ALREADY`、`VERDICT: PASS`。
相机端启用 USB RAW 后：
`SDK_KMOD_DMA=LOADED`、`SDK_KMOD_DMA_MINOR=0x36`、`SDK_PTP_RAW=BURST15_OK`、
`SDK_PTP_RAW=HOOK_OK`、`SDK_PTP_RAW=ON`。
打补丁后的 dmesg：
`a7r3_dma: ready dev=/tmp_bt/a7r3_dma (10:54) dma330_ioctl=5f4984a4 desc=ffdd0000/00610000 armed=1`
（`dma330_ioctl=` 只是模块打印的地址，不是 CamAif 地址）。

## PC 配套 GUI

上游 v3.4 release：
<https://github.com/Kevin2651486613/a7r3-ram-extension-menu/releases/download/v3.4/A7R3_PTP_Raw_GUI.exe>
大小 32,146,513 B，SHA-256
`d62602a7a2181c68a4a4f397a60cc4c5aadd070be02fb17c0dfebf15973c3238`（与 release
digest 一致）。PyInstaller 内主脚本 `pc_ptp_raw_gui`，CustomTkinter 6.0.0；
内嵌 PyUSB 后端、默认 `0x0C33`（GUI 有 USB PID 输入框，A7R3A 请填 `0x0D9B`），标题还写 ILCE-7RM3。它未入库源码；本仓库
`dist` 保存了该官方资产。对应 CLI：`dist\pc_ptp_raw.py`、`dist\arw_dng.py`。

使用：

1. 注入 V2.22fix 正式版（`dist/addon_lut.so` + WB FL4 + A7R3A DMA；一键注入仍用
   `prebuilt/` 的配套模块），打开「USB RAW直出」。
2. 相机 USB 连接切 PC Remote（**A7R3A=054C:0D9B**；R3=0C33），Windows 需临时绑定
   libusb-win32；本机 `libusb0.dll` 已在 System32。
3. 运行 `dist\A7R3_PTP_Raw_GUI.exe`，选连接/信息，确认 `slot_track` 标志和
   slots `armed=1`，然后开始监听连拍并导出。

## Android 2.0.2fix：内置 V2.22fix clean addon（当前发布）

`A7R3A-OTG-Injector` 2.0.2fix（versionCode 19，versionName `2.0.2fix`，同 debug 签名）：

- APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.2fix.apk`，1,543,374 B，
  SHA-256 `02d30111a1c35c10a6e9f5d68484033fe0a553c6f4fd4395db45d9ea78f7ecbd`
- 内置 addon `5675fd9c…`（2,434,076 B）与 FL4 `6b6c7564…`（50,944 B），DMA 与
  loader 未变；`MENU_VERSION=V2.22fix`，与 `update/manifest.json` 一致
- 包体构造、签名 v2/v3、zipalign、badging、包内四个载荷 SHA-256 均通过离线校验；
  本轮没有手机安装/UI/更新器/实际 RAW 拉帧与预览验收
- 详见 `..\A7R3A-OTG-Injector\docs\MOBILE-2.0.2fix.md`

## Android 2.0.2：内置 V2.21 addon/FL4（历史发布）

`A7R3A-OTG-Injector` 2.0.2（versionCode 18，同 debug 签名）：

- APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.2.apk`，1,486,030 B，
  SHA-256 `f9a84ad4e085cbdf3bb54fdea3d45fd1c45f06710e0a95423327f764e681670d`
- 内置 addon `97c1bb31…`（2,275,612 B）与 FL4 `6b6c7564…`（50,944 B），与 V2.21
  `dist/` 及 `update/manifest.json` 一致；DMA、loader、UI、资源与更新代码不变
- 相对 2.0.1 只替换 addon/FL4 并更新版本号/发布文档；本轮真机验证只覆盖固化启动与
  相机端 PTP RAW 激活日志，手机 UI、Git 更新、LUT/WAV、实际拉帧与预览未重新真机验收
- 详见 `..\A7R3A-OTG-Injector\docs\MOBILE-2.0.2.md`

## Android 2.0.1：内置 aspect43 修复 addon（历史发布）

`A7R3A-OTG-Injector` 2.0.1（versionCode 17，同 debug 签名）：

- APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.1.apk`，1,486,030 B，
  SHA-256 `29a809dfe17b226429d58c0288d1f06324c46fff4ab8ac4c2d08e004573d9966`
- 内置 addon `426be539…`（2,275,400 B），与 V2.20 `dist/addon_lut.so` 及
  `update/manifest.json` 一致；FL4、DMA、loader、UI、资源与更新代码不变
- 相对 2.0.0 只替换 addon 并更新版本号/发布文档；真机验证边界与 2.0.0 相同，
  详见 `..\A7R3A-OTG-Injector\docs\MOBILE-2.0.1.md`

## Android 2.0.0：UI/Git 更新/可选资源 + 保留 RAW 监视/传输（历史发布）

`A7R3A-OTG-Injector` 2.0.0（versionCode 16，同 debug 签名）：

- APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-2.0.0.apk`，1,481,934 B，
  SHA-256 `d1bda4f6c42994d528a9bfe6e70b62704bd35239a5cdc32d966c18c1144033c4`
- 单 Activity `AppShell`：可折叠侧栏 + 底部 `注入/监视/传输/设置`；上游、许可、许可全文与
  APK 签名证书集中到 `设置 → 关于与许可`
- 设置页读取本仓库 `update/manifest.json`（GitHub raw → jsDelivr），只更新
  `addon_lut.so`/`a7r3_fl4_r3a.ko`/`a7r3_dma.ko`；loader 固定随 APK。下载执行大小、
  SHA-256、ARM ELF 类型校验后原子切换，可恢复内置
- 资源页附带 6 个 LUT + 7 个 WAV：可选一个 LUT 上传为 `/tmp_bt/a7r3_looks.bin` 随 addon
  在 Service Mode 加载；LUT/WAV 可经 SAF 写入用户选择的相机 SD 的 `LUT\`/`SHUTTER_SFX\`。
  WAV 无 RAM 路径；Service Mode 无 SD 挂载
- RAW 页拆为监视/传输，共用同一 PTP 会话；保留 `Arw2Preview` 最新帧预览、监听存 `.bin`、
  拉取、drain 与文件列表
- 离线验证：APK 构建/签名/资源与 DEX 检查通过；**UI、Git 下载应用、SAF 写入、RAM LUT、
  RAW 拉帧/预览均未真机验证**。详见 `..\A7R3A-OTG-Injector\docs\MOBILE-2.0.0.md`

## Android 1.3.2：USB-C 直传 RAW（基础版本）

`A7R3A-OTG-Injector` 1.3.2（versionCode 12）已打包（历史快照）：

- addon = v34-ptp2 `/tmp_bt` fallback（2,266,664 B，SHA `2dc26eac…5598e4`）
- WB FL4 = 50,192 B `1723b6bb…e02e`
- A7R3A patched DMA ko = 10,512 B `263e6b77…96e7d`
- loader 不变 41,064 B
- 新增 `RawActivity` + `PtpRawSession`：USB Host PTP（0x9F01..0x9F05）读帧保存 `.bin`

手机注入时 `InjectionEngine` 现在把 `a7r3_dma.ko` 上传到相机 `/tmp_bt/a7r3_dma.ko`。
addon 的 `a7r3_kmod_ensure_dma()` 先普通文件读取 `/tmp_bt/a7r3_dma.ko`（APK 上传），
读不到才回退 SD `A7R3EXT\A7R3_DMA.KO`；因此手机只靠注入可打开 USB RAW（无需 PC 放卡）。
主界面新增「USB-C RAW 直传（实验）」按钮；相机端必须已注入 1.3.2 内置的 addon/FL4/DMA，
打开「USB RAW直出」且 `armed=1`，再切 USB 连接=PC Remote（**A7R3A=054C:0D9B**）并接 OTG。

### 1.3.1 的 PID 修正（实测找不到相机的根因）

libgphoto2 相机表：

- `Sony:Alpha-A7r III (PC Control)` = `0x054C:0x0C33`
- `Sony:ILCE-7RM3A (PC Control)` = `0x054C:0x0D9B`

1.3.0 沿用上游 PC 客户端给 R3 的 0x0C33，所以 A7R3A 即使正确切到 PC Remote 也找不到。
1.3.1 `PtpRawSession` 同时支持 0x0D9B（优先）与 0x0C33；找不到时会逐条打印当前 Sony
USB 设备的 VID/PID 供诊断。官方 PC GUI 的「USB PID」输入框也需改 `0x0D9B`；
本地 `dist\pc_ptp_raw.py` 的默认 PID 已改为 0x0D9B（`--pid 0xD9B` 亦可显式指定）。

### 1.3.2：连接后无帧拉取 / 命令间竞争修正

1.3.1 已实测连接成功：`SDIO_Connect`、`INFO`、`SLOTS` 都正常，`armed=1 write_seq=0
last_pa=0 last_bytes=0`。此时点「拉取最新一帧」出现
`USB bulk IN 超时 (wanted 12, got 0, result=-1)`。

- 此时尚未拍过照片，`last_pa=0`；相机端 `handle_pull_pa` 的 pa=0 分支应回 RESP 0x200F，
  手机却没有收到；怀疑下一条命令在相机 worker `rearm_rx()` 前到达而被丢。
- 1.3.2 「拉取最新一帧」先读 SLOTS；`last_pa==0` 时只提示先拍照，不再发 PULL_PA。
  有帧时用显式 `last_pa`、`last_bytes`（非 0 时）拉取。
- 每条 PTP RESP 消费完后 `PtpRawSession` 等 25 ms 再返回，给相机端 worker 时间重新
  arm PTP 接收；watch 循环内 SLOTS→PULL 也受此保护。
- 待实测：1.3.2 → 开始监听新 RAW 帧 → 在相机上拍照，检查新 seq、PULL_PA 数据与 .bin 保存。

Android 端的限制/待验证：

- 1.3.0 因 PID 错误未找到相机；1.3.1 修正 PID 后已成功连接并读到 INFO/SLOTS。
  1.3.2 的真机拍照→拉帧→保存结果待用户复测。
- 保存 `.bin` 是相机 cRAW payload（典型 42,560,000 B），**尚未在手机上封装 ARW/DNG**。
- 使用 `UsbDeviceConnection.bulkTransfer` 每包 16 KiB 的分片 + 内部缓冲拼接；性能依手机 USB 栈而定。
- 可能需要在手机上关闭「USB 调试」/系统自动绑定驱动，部分 ROM 可能拒绝 detach kernel driver。

### Android 1.3.5：USB RAW 延迟激活 + 最新 RAW 帧手机预览 + 删除弹窗修复

`A7R3A-OTG-Injector` 1.3.5（versionCode 15，同 debug 签名）已打包：

- addon = `1c1eeb23e3aa2ac9e335b6ba242c7d9dfa2c04ceab695b31a0c0666be3fdfb3a`（2,267,608 B；
  USB RAW 不置灰/延迟激活 + 相册删除弹窗上键修复 + 固化健康标记）
- WB FL4 = 50,192 B `1723b6bb…e02e`，A7R3A DMA = 10,512 B `263e6b77…96e7d`，loader 不变
- APK：`..\A7R3A-OTG-Injector\dist\A7R3A-Injector-Mobile-1.3.5.apk`，1,189,483 B，
  SHA-256 `f498f3ee461ce52b97beb84b3e64c06b9cf08d1deac106caa4bf95830a46643a`
- 新增 `Arw2Preview.java`：纯 Java 移植桌面 `arw_dng.py`，手机本地把 cRAW 解码为 1600×1064 预览
- `RawActivity` 新增预览区；监听/拉取可生成预览；新增“实时监看最新帧（不逐帧存盘）”：
  轮询 SLOTS 只拉最新槽，解码/传输期间积压的旧帧会被跳过
- USB RAW 菜单不再等两库加载后才可选；早期先开启记录 `ON_PENDING_LIBS`，切 PC Remote 后自动
  `LIBS_READY`/`ON`。`a7r3_ptp_raw_set_enabled(1)` 与 `CONFIG.CFG` 的 `ptp_raw=1` 均可延迟激活
- 相册删除确认弹窗：`pb_wave_key_cb` 在焦点模块报告原生弹窗抑制时不再截获上键；
  `pb_wave_tick` 在弹窗期间隐藏波形与清晰度评分，修复第一次上键先显示波形/焦点/评分
- 离线验证：Java 与 Python ARW2 解码逐值一致（随机 128×16 载荷 bayer 大端流 SHA-256 均为
  `7cea678b32acf202253136994635d8a8f5eba7790d2e03d624c010d2eada39b1`）；合成预览相关系数
  0.999969、平均绝对差 0.50/255；桌面 JVM 完整 42.56 MB 一帧约 340 ms
- 真机拍照→拉帧→手机预览、延迟激活与删除弹窗修复仍待复测
  （见 `..\A7R3A-OTG-Injector\docs\USB-RAW-1.3.5.md`）

该预览是相机**已拍摄帧**的本地解码显示，不是取景器式连续直播；手机仍只保存 `.bin`，不封装 ARW/DNG。

## 待办

- 在 Windows 上用 GUI 或 Android 2.0.2fix 实测实际 RAW 传输（拍照后 watch / 实时监看 + 手机预览），
  以及 USB RAW 先开启→切 PC Remote 自动激活、相册删除确认弹窗上键行为；另复测 UI、Git 更新、
  SAF 资源写入与 RAM LUT 加载；并在真实 A7R3A 上复测原生 4:3 + JPEG 单独拍摄不再误报空间不足。
- V2.22fix 已同步 `dist/addon_lut.so`、FL4、DMA、`dist/README.md` 与 SHA256SUMS，并已
  重建 Android 2.0.2fix APK 与可选固化 ZIP；安卓/固化只做离线验证。上列真机项完成后
  只更新验证记录，不把未测项写成通过。
- WB LPF 阻尼已在 V2.21 FL4 实现并由用户真机复测通过（日志不记录各档视觉差异）；
  V2.22fix 已恢复 LIRO“插灯曝光模拟”，弃用的 Shot Result Preview 直接命令与探针已删除。
