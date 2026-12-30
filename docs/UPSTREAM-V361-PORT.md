# 上游 v3.6.1 移植记录（A7R3A / V2.23-dev，历史）

> **本文件已由 [UPSTREAM-V362-PORT.md](UPSTREAM-V362-PORT.md) 取代。** 下面的 v3.6.1
> 构建与 B 槽 `seq=11` 验证保留为历史记录；当前 v3.6.2 候选在 A 槽 `seq=15`。

日期：2026-12-30  
状态：**移植候选已写入 G 卡 B 槽 `seq=11`，并完成冷启动启动/就绪验证，不是正式 Release**。
没有写入相机 Flash；A 槽 `seq=9`（V2.22fix）保留，`dist/` 未更新。当前仍基于上游
v3.6.1；v3.6.2 的 PR #37 等尚未并入（PR #36 的 BULB14 ARM 修复已由本地实现覆盖，见 §9）。

## 1. 基线、范围与原则

- 旧版对照基线：**V2.22fix**（tag `V2.22fix`，commit `782a947`），上游 v3.4。
- 新上游：**v3.6.1**，commit `a4ef4909b914e1b65f6c9fd79761577fc86c0826`。
- 基线切换：`main` 已回到 V2.22fix；实验提交由
  `feat/upstream-v361-merge` 完整保留。正式开发在 `port/upstream-v361` 分支。
- **不保留**“曝光补偿波轮自定义”实验功能（EV 目标映射、`ev_target` 配置、
  ISO/光圈/色温接管及其菜单项均未带入）。旧版 EV 补偿与长按调 EV 行为原样保留。
- 移植不以“能编译”代替“功能存在”。v3.6.1 的五个新模块均实际编入，不再用
  `A7R3_FEAT_*=0` 的 no-op 桩占位。

## 2. 合并方法

不是用上游源码覆盖旧版，而是以 **v3.4 为共同祖先**，对旧版 V2.22fix 与上游 v3.6.1
做三方归并：

1. `vendor/upstream-src` 导入上游 v3.6.1 全部 150 个文件。
2. V2.22fix 直接改过的 15 个 vendor 文件逐文件三方合并；A7R3A 旧修复与上游新改动同时保留。
3. `local/` 覆盖层继续优先；其中 `a7r3_aspect43.c` 与上游 v3.6.1 的新防 UAF 改动合并。
4. 新上游字体由 v3.6.1 自带字体文件替换（旧版 OTF/OFL 字体重生成的差异不再重复带入）。
5. 继续使用本仓库的 `rebase_latest.py`、`port_patches_latest.py`、`carry_map.json`、
   `rt_map.json` 与本地 `local/` 覆盖层生成 `build/src`。

## 3. 旧版 V2.22fix 回归对照

### 3.1 函数、菜单与旧配置保留

按源码静态对照（V2.22fix → 当前 `vendor/upstream-src`）：

- `PROC_ID_EXT_*`：旧版 **119 个全部保留**，v3.6.1 新增 24 个。
- `CFG_INT` 配置键：旧版 **85 个全部保留**，v3.6.1 新增 15 个。
- `local/` 的 A7R3A 专用实现继续覆盖：LIRO、aspect43、STAPLE、Wi-Fi 5G、
  BULB14 user 接口、DMA ABI、A7R3A 入口与 runtime resolver。
- 未发现把 v3.6.1 新功能编成 no-op 却保留菜单项的情况。

### 3.2 逐项带过来的 V2.22fix A7R3A 修复

- **PTP RAW 启动前预开启**：配置项不再要求 `libptp/libInfraUsbCmn` 已加载；
  `a7r3_ptp_raw_tick()` 在切换 PC Remote、库出现后继续激活；菜单不再因库未加载整行置灰。
- **长按按键调 EV**：不再要求先打开“屏蔽物理曝光波轮”；旧版描述与灰显条件恢复。
  独立“屏蔽物理曝光波轮”功能仍在。
- **菜单弹窗安全**：`g_mlt_popup_open` 状态缓存保留，`any_popup_open()` 不解引用可能已释放的
  UI 指针。
- **径向快捷键 7 与 EV 长按键冲突**：保留 V2.22fix 的 `Fn..C4` 范围判断，避免把
  “多选择器中央”误清为 EV 长按键。
- **帧缓冲叠加层**：旧版逐表面 underlay 捕获、透明叠加、快速刷新与恢复逻辑全部保留；
  同时将 v3.6.1 新增的 FTP HUD 接入同一套 underlay 机制，并纳入叠层互斥/重绘。
- **LUT 扫描**：保留一次驱动获取、同时扫描 `LUT/ZVC`、启动时 SD 扫描及旧版 LUT 列表修正。
  `port_patches_latest.py` 的 A7R3A 补丁锚点仍全部通过。
- **APK 注入**：DMA 模块优先从 `/tmp_bt/a7r3_dma.ko` 读取，失败再回退 SD。
- **相册删除确认弹窗**：保留旧版 `pb_wave` 对原生弹窗的抑制判断，避免第一次上键被示波器截获。
- **实时取景波形**：保留 400 ms UI 过渡隐藏窗口和 `set_scaled` 路径。
- **aspect43**：保留 A7R3A 的 converter table、缓存重建、3:2 回退与启动延迟重建路径；
  同时并入 v3.6.1 移除悬挂旧表释放的防 UAF 修复。
- **调试日志移除不作为能力**：只保留会影响行为的旧补丁；旧版删掉的调试打印不视为功能。

## 4. v3.6.1 新内容与 A7R3A 落点

### 4.1 现有模块更新

已编入 v3.6.1 的运行时中英文（`a7r3_i18n.c`、`a7r3_draw_latin4.c`、字库与
i18n 表）、显示校准 v2.1、回放双指缩放、手势/菜单触摸更新、视频/STAPLE/LIRO
相关上游改动。`A7R3_EXT_VERSION` 显示为 `V2.23-dev`，目标为
`ILCE-7RM3A fw1.00`，不再误报 A7R3 v3.10。

### 4.2 五个新模块

| 功能 | 源码/构建 | A7R3A 处理 | 当前验证边界 |
|---|---|---|---|
| 后台 FTP 上传 | `a7r3_ftp_sync.c` 已实际编译并启动 | 沿已验证的 `FSYS/TNTFS` A7R3A 地址表；Wi-Fi/FTP 只用通用接口 | 未上机；需分别验证配置、Wi-Fi、上传及关闭 |
| Gyroflow v2.0 | `a7r3_gyro_log.c` 已实际编译并启动 | viewUnified2 API 改用运行时符号解析；签名与 A7R3A PLT/函数核对通过；物理地址沿用已验证的 A7R3A 共享 LV/DRAM 映射 | 传感器物理地址与录制文件需真机核对 |
| 视觉自动抓拍 | `a7r3_vis_trig.c` 已实际编译并启动 | LV 映射 0x240C5000/半分辨率偏移与 V2 现有模块一致；四个 viewUnified2 调用经 `rt_map` 解析 | 取景亮度、静止判断和自动快门需真机核对 |
| 10MP 像素合并 | `a7r3_pixel_bin.c` 已实际编译并启动 | `MakeRawInfoArea` 的 12 字节 prologue 在 A7R3A `libObj.so` 唯一定位到 `0x00CA7624` | 需拍摄 RAW 验证尺寸/相位/关闭恢复 |
| LA-EA5 增强 | `a7r3_laea5.c` 已实际编译并接入启动入口；A7R3A 内核 `a7r3_laea5_af_r3a.ko` 已构建 | 22 个代码/数据 patch 点的原字节全部与本机 `av-cam.bin` 逐项核对；CMD3D/CMD5A、发送函数、回调、BodyCap、能力表及 Camera::Lens/LC 均改用 A7R3A 地址 | 内核 ELF/模块元数据与源码检查通过；**尚无 LA-EA5 硬件实测**。内核已放到 G 卡 `A7R3EXT\LAEA5_AF.KO` |

### 4.3 回放缩放的已知边界

- v3.6.1 的直接 `ModelPbZoom`/缩放比例路径全部按 A7R3A `viewUnified2.so` 的 PLT 与
  `libObj.so` 唯一 16 字节 prologue 重新定位，并写入 `tools/carry_map.json`：
  - `ViewBase::openView` / `closeView` PLT
  - `requestModelExecute`、`getModelInfo`、`ParamList`、`ParamInt` 接口
  - `LIBOBJ_ZOOM_APPLY_OFF = 0x0014C038`
- A7R3A fw1.00 的本地库集合是 `viewUnified2/4/7.so`，没有 R3 v3.10 的
  `viewUnified3/5.so` 映射表。`pb_focus` 中依赖 R3 硬编码 vtable 的
  `ViewZoomPb`/`ViewDeleteThis4Single` 钩子因此在 `A7R3A_BUILD` 下停用，未冒险套用 R3 偏移。
- 旧版删除确认弹窗屏蔽仍由 `a7r3_fb_pb_box_is_suppressed()` 路径负责；直接缩放 API、
  手势缩放、缩放比例钩子保留，待真机验证。

### 4.4 内核侧

- **FL4 / BULB14 方案 A**：新增 `kmod/fl4/a7r3_bulb14_data.h`，使用 A7R3A 的入口
  `0x6391A3A2`、续跳 `0x6391A3AF`、校验调用 `0x638E2351` 与运行期指针槽
  `0x64747874/0x64744680`。旧的 96 字节尾部补丁（`0x6391A56E`）在开启/关闭时自动清理，
  用户态 BULB14 ABI 未变。入口使用本地已验证的 ARM 跳板（`build_movwt_jump`），
  没有沿用上游把 ARM 入口强行置 Thumb 位的生成方式。
- **LA-EA5**：新增 `kmod/laea5/a7r3_laea5_af.c`、`meta_laea5_af.S`、`build_zig.ps1`。
  使用 A7R3A `CMD3D/CMD5A`、`SEND_CMD_FN`、`CMD_CB_VA`、`CAPS_4D49E`、BodyCap
  `0x63F10DF9` 及 Camera::Lens/LC 映射；未带入 R3 绝对地址。
- **内核产物**：
  - `build/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko`：**51,924 B**，
    SHA-256 `cbe29e146a8ed87a32e7fd63fb306a7df4502952111bd185ca2b29762ea6a9f1`；
  - `build/a7r3_laea5_af_r3a.ko` / `prebuilt/a7r3_laea5_af_r3a.ko`：**5,040 B**，
    SHA-256 `542d351da92eb1e98c1d77aa4c836746697c0e23e862070d4300025283aacfe8`；
  - 两个模块均为 ARM `ET_REL`、`e_flags=0x05000200`、`.gnu.linkonce.this_module`
    为 `0x13c`，LA-EA5 强未定义符号仅 `printk`/`stop_machine`。
- DMA 仍为 V2.22fix 的 A7R3A `263e6b77…`，`dist/` 中的正式 FL4 仍是
  `6b6c7564…`。

## 5. 离线构建与检查

- 工具链构建成功：`build/addon_lut.so`，**2,978,060 B**，强未定义符号 **0**，
  冻结部署件 SHA-256 `d23ad4f3a76039397f176ffb34841ea7cfc423e77ae6028cc52c51a3da7b7c94`。
- v3.6.1 五个模块都在构建源列表内并被 `local/a7r3a_entry.c` 真正调用 install；
  没有 `A7R3_FEAT_*=0`。
- FL4 与 LA-EA5 内核均已单独构建并通过 ELF/重定位/未定义符号检查；FL4 新入口已在
  反汇编中确认是 ARM，补丁目标未置 Thumb 位。
- 置灰/就绪静态核对：`a7r3_pixel_bin_is_ready()` 依赖的 A7R3A `libObj.so`
  `0x00CA7624` 处 12 字节 prologue 已从本机库提取并逐字节匹配；gyro/visual-trigger
  安装成功即置 ready，LA-EA5 install 后 `is_ready()` 返回已安装状态，FTP 就绪依赖
  `libInfraFsys.so`（生成源中已使用 A7R3A 沿用偏移），BULB14 ready 依赖新 FL4 的
  `0x6391A3A2` 原 12 字节检查（已与本机 av-cam 核对）。**冷启动后的运行期日志仍待读取。**
- `tools/check_aspect43_fix.py` 通过。
- `tools/check_liro_fix.py` 通过。
- 扩展 `tools/check_v361_carry.py`：检查旧版功能修复、PTP/EV 置灰修复、新模块编译与
  A7R3A 缩放/像素合并地址、五个新模块的 install 调用、BULB14 方案 A / LA-EA5 的
  A7R3A 内核地址以及禁止回退到 R3 常量。
- 新增 `tools/gen_i18n.py` 与 `tools/i18n/` 运行时中英文目录；生成表与 JSON 目录
  `--check` 一致。
- 构建还会检查 `tools/rebase_latest.py` 的补丁和上述回归脚本。

## 6. 尚未完成 / 下一步

1. **冷启动启动/就绪验收已完成**：`STATE=OK slot=B seq=11`，`addon_log.py` 判定 PASS，
   无 `SDK_FAULT`（见 §7、§8）。
2. 逐项验证：旧菜单与旧功能的开启/关闭/恢复；PTP RAW 预开启；EV 长按；
   运行时中英文；FTP、Gyroflow、视觉抓拍、10MP、直接缩放。
3. 内核侧硬件验证：BULB14 方案 A 长曝拍摄（并与旧尾部方案对比）；LA-EA5 需要
   LA-EA5 转接环 + A 口螺丝刀镜头实测；Gyroflow 的物理地址仍需上机核对。
4. 上述通过前不更新 `dist/` 正式载荷、不发布 Release，也不写相机 Flash。

## 7. 2026-12-30 G 卡 B 槽固化注入记录

- 写前只读状态：A `seq=9`（V2.22fix，plugin 2,434,076 B / FL4 50,944 B），
  B `seq=10`（上次被否决的实验候选，plugin 2,686,408 B / FL4 50,944 B），
  `STATE=OK slot=B seq=10`，无 `DISABLE`。
- 写前备份：`E:\A7R3A\persist-backups\pre-v361-inject-20261230-194258\A7R3EXT`
  已逐文件 SHA-256 校验（15 个文件，0 不一致）。
- 写入：B 槽 `seq=11`，manifest digest `e7db832a1970ad64`；插件 2,978,060 B、
  FL4 51,924 B。A 槽和 `STATE.BIN` 未改动；`G:\A7R3EXT\LAEA5_AF.KO` 写入
  5,040 B。三份写入文件均已从卡上回读 SHA-256 一致，并执行
  `Write-VolumeCache -DriveLetter G`。
- 冷启动后状态：`STATE=OK slot=B seq=11`，loader 已选择 B 新槽并通过健康门。

## 8. 冷启动日志验收（2026-12-30）

- 冷启动后 SD 状态：`slot A: seq=9`（V2.22fix 未动），
  `slot B: seq=11`，`state: OK slot=B seq=11`，无 `DISABLE`。
- 通过只读 Service Mode 读取 `/tmp_bt/addon.log`（6,570 B；未注入任何模块），
  并运行 `tools/addon_log.py`：**VERDICT: PASS**。日志开头为
  `SDK_TAB7_ALIVE`、`SDK_A7R3A_PORT_ALIVE`、`SDK_PORT_UPSTREAM=v3.6.1`，
  末尾有 `SDK_TOAST_SHOWN`、`SDK_INSTALL_COMPLETE`。
- 启动就绪标志：`SDK_TAB7_INSTALLED=0x1`、`SDK_LUT_READY=0x1000f`、
  `SDK_BULB14_READY=0x10000`、`SDK_ASPECT43_READY=0x10000`、
  `SDK_STAPLE_READY=0x10000`、`SDK_GYRO_LOG_READY=0x1`、`SDK_VTRIG_READY=0x1`、
  `SDK_LAEA5_READY=0x10000`、`SDK_PBIN=READY`、`SDK_FTP=READY`。
- 日志中没有 `SDK_FAULT`、`MISMATCH`、`RT_MISS`、`ERR` 或加载失败。
  实际测试记录包括：`SDK_KMOD_LAEA5=LOADED`、`SDK_LAEA5_SET=0x1` 及之后的
  `UNLOADED/0x0`；`SDK_PBIN=HOOKED` 及之后的 `UNHOOKED`；
  `SDK_GYRO_LOG_EN=0x1`；视觉抓拍 `SDK_VTRIG_SHOT` 递增到 `0x2000009` 后
  `SDK_VTRIG_MODE=0x0`。
- 唯一的非 READY：`SDK_PTP_RAW=NOT_READY`。这是 PTP 库尚未被拉起时的运行期状态；
  V2.22fix 已经移除菜单的 `!a7r3_ptp_raw_is_ready()` 置灰条件并保留延迟激活，
  因此它不是菜单置灰，也不是故障。**BULB14 本轮日志只有 READY 查询成功，未看到
  `SDK_BULB14_SET=1`，方案 A 的实际 14-bit 拍摄仍需单独验证。**
- 日志读取结束后驱动已恢复为 Windows 原生 `USBSTOR`。

## 9. 上游 v3.6.2 跟踪（2026-12-30 19:32）

- 当前移植基线为上游 **v3.6.1**（commit `a4ef490`）。上游 30 分钟内已发布
  **v3.6.2**（`89a99d3`），合并了 PR #36、PR #37 以及 `91da6e2` 等改动。
- **PR #36（`fix(bulb14): enter the 14-bit Bulb hook in ARM state`）**：
  修复 BULB14 钩子入口被错误置 Thumb 位。本仓库的 A7R3A BULB14 移植在
  构建时已采用 ARM 入口并使用不置 Thumb 位的 `build_movwt_jump`，因此
  **当前 FL4 已经具备同等修复**；这并不表示 v3.6.2 整体已并入。
- **PR #37（`feat(raw-ov): add RAW correction bypasses for astrophotography`）**：
  新增五项 RAW 处理旁路（PGA、Lim28、SHD、LGA、MXCM），带新的内核控制字
  `0x7E66`、`a7r3_raw_ov_data.h`、`a7r3_raw_overrides.c` 及菜单。**尚未移植**；
  其地址、17 个签名和 11 个守卫均为 A7R3 v3.10，需要重新定位到 A7R3A `av-cam`。
- **`91da6e2`（SDK_EXT_VER、回放 IndexPb 触摸、删除弹窗波形守卫等）**：
  **尚未移植**；其中 IndexPb 依赖 `viewUnified3/5.so`，而 A7R3A 库集合没有这两个
  视图库，相关钩子在当前 `A7R3A_BUILD` 中本来就按要求停用，需要单独做 A7R3A 适配。
- 因此当前相机日志中仍显示 `SDK_PORT_UPSTREAM=v3.6.1`，这是准确的；本次没有把
  v3.6.2 的 RAW 旁路和新增播放触摸逻辑带入固件。
