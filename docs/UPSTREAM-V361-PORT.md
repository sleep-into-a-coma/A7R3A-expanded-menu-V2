# 上游 v3.6.1 正式移植记录（A7R3A / V2.23-dev）

日期：2026-12-30  
状态：**正在移植，未作真机验收，不是正式 Release**。本轮只修改本地源码与构建产物，
没有写入相机 Flash，也没有改 SD 固化槽或 `STATE.BIN`。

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
| LA-EA5 增强 | `a7r3_laea5.c` 已实际编译；**未移植/构建配套内核** | 未把 R3 v3.10 的绝对地址照搬；R3 v3.6.1 仓库本身也未附带 `a7r3_laea5_af.ko` | **当前无 `A7R3EXT\LAEA5_AF.KO`，按键只会尝试加载失败，不宣称可用** |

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

- 当前仍使用 V2.22fix 已验证的 A7R3A FL4 `6b6c7564…` 与 DMA `263e6b77…`。
- 上游 v3.6.1 的 FL4 内核侧 BULB14 方案 A 变更尚未移植到本机 A7R3A FL4；
  v3.4→v3.6.1 用户态 `a7r3_bulb14.c` 接口未变，因此现有 A7R3A BULB14 功能不被破坏，
  但这不是完整的内核侧升级。
- LA-EA5 的 R3 专用补丁（绝对地址、BodyCap、0x5A 能力表等）没有未经映射地强塞进 A7R3A。
  未提供 A7R3A 配套内核前，不把它记为已完成移植。

## 5. 离线构建与检查

- 工具链构建成功：`build/addon_lut.so`，**2,978,060 B**，强未定义符号 **0**。
- v3.6.1 五个模块都在构建源列表内；没有 `A7R3_FEAT_*=0`。
- `tools/check_aspect43_fix.py` 通过。
- `tools/check_liro_fix.py` 通过。
- 新增 `tools/check_v361_carry.py`：检查旧版功能修复、PTP/EV 置灰修复、新模块编译与
  A7R3A 缩放/像素合并地址。
- 新增 `tools/gen_i18n.py` 与 `tools/i18n/` 运行时中英文目录；生成表与 JSON 目录
  `--check` 一致。
- 构建还会检查 `tools/rebase_latest.py` 的补丁和上述回归脚本。

## 6. 尚未完成 / 下一步

1. 真机验证新构建（建议先只跑 A 槽/旧回的 B 槽冷启动方案，先不改 FL4 二进制）。
2. 逐项验证：旧菜单与旧功能的开启/关闭/恢复；PTP RAW 预开启；EV 长按；
   运行时中英文；FTP、Gyroflow、视觉抓拍、10MP、直接缩放。
3. 决定是否继续移植 LA-EA5 内核与 BULB14 方案 A 到 A7R3A FL4/独立 KO。
4. 上述通过前不更新 `dist/` 正式载荷、不发布 Release，也不写相机 Flash。
