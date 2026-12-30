# 上游 v3.6.2 移植记录（A7R3A / V2.24-dev）

日期：2026-12-30  
状态：**源码、addon 与 FL4 已构建并写入 G 卡 A 槽 `seq=13`；冷启动与 RAW 旁路真机验收待执行。**
没有写入相机 Flash；A 槽以前的 `seq=9` 已被新槽覆盖，B 槽 `seq=11`（已验证的 v3.6.1
候选）保留作为回退。`dist/` 与正式 Release 仍是 V2.22fix，未切换。

## 1. 基线与合并范围

- A7R3A 本地基线：`V2.22fix`（`782a947`）及已验证的
  [v3.6.1 移植](UPSTREAM-V361-PORT.md)。
- 新上游：**v3.6.2**，tag `v3.6.2` / commit `89a99d3`（2026-12-30 19:32 +0800）。
- 本分支：`port/upstream-v361`（名称沿用，内容已更新到 v3.6.2）。
- 上游 v3.6.2 包含：
  - PR #36：14-bit Bulb 钩子以 ARM 状态进入；
  - PR #37：RAW 处理旁路（PGA / Lim28 / SHD / LGA / MXCM）；
  - `91da6e2`：`SDK_EXT_VER`、删除弹窗波形守卫、安全的 IndexPb 触摸与触控增强；
  - 文档、预编译载荷和版本号更新。

归并时先对 CRLF/LF 做规范化。v3.6.2 相对 v3.6.1 改动的 17 个文件全部进入
`vendor/upstream-src`，其中 `core/a7r3_version.h` 仅版本行与本地冲突，已明确保留
`V2.24-dev` / `code11 / A7R3A V2` / `ILCE-7RM3A fw1.00`。其余本地修改均自动保留。
新增的 RAW 用户态模块与本地 FL4 均已实际编译，不是 no-op 桩。

## 2. 版本与启动日志

- `core/a7r3_version.h`：`A7R3_EXT_VERSION = "V2.24-dev"`。
- `local/a7r3a_entry.c` 启动日志：
  - `SDK_PORT_UPSTREAM=v3.6.2`
  - `SDK_EXT_VER=V2.24-dev`
- addon 安装顺序新增 `a7r3_raw_overrides_install()`（位于 `a7r3_bulb14_install()` 之后），
  卸载时在 `a7r3_bulb14_remove()` 之前调用 `a7r3_raw_overrides_remove()`，对称恢复五个
  RAW 数据字节。

## 3. RAW 旁路 A7R3A 移植

### 3.1 数据字节与描述符

`av-cam.bin` 基址 `0x635c6000`。五个控制字节如下，含义与上游一致：

| 位 | 功能 | A7R3A VA | 原厂值 | 旁路值 |
|---|---|---|---:|---:|
| `0x01` | PGA 133/128 增益 | `0x6465cb2d` | `0x00` | `0x10` |
| `0x02` | Lim28 空间钳位（吃星滤镜） | `0x6467bf0b` | `0x00` | `0x01` |
| `0x04` | SHD 镜头阴影 | `0x6467bf0d` | `0x00` | `0x01` |
| `0x08` | LGA 左右半幅增益 | `0x6467bf0a` | `0x00` | `0x01` |
| `0x10` | MXCM PDAF 串扰 | `0x64370e92` | `0x14` | `0x00` |

- A7R3A MXCM 描述符同样在运行期构造，地址 `0x64370e92`。描述符字节 1..31 必须匹配
  A7R3A 构造函数在 `0x6396b374` 写入的尾部：
  `02 02 00 7f 9f f2 63 a5 9f f2 63 93 9f f2 63 ba 8b e3 63 6c 8a e3 63 da 8c e3 63 8c 8b e3 63`。
- `kmod/fl4/a7r3_raw_ov_data.h` 是 A7R3A 独立地址表；它不包含 R3 的 RAW 地址。
- 上游使用 FD `0x7E66`；A7R3A 本地 ABI 在 v3.4 已将 `0x7E66` 分配给 WB，因此本移植
  将 RAW 控制字分配到下一个空闲 fd **`0x7E67`**，其余命令/错误码/位定义与上游一致。

### 3.2 17 个锚点与 11 个运行期守卫

- 四个 GOT 槽位已核对为：
  - `0x6474a3a8 → 0x6467bf0a`（选项块）
  - `0x647481c8 → 0x6467befb`（每任务副本）
  - `0x64749524 → 0x6465cb2c`（PGA 半字）
  - `0x6474d93c → 0x64351f08`（MXCM 备份记录；仅读取附近强制开关，不写记录）
- 十三个代码/字面量锚点按 A7R3A 实际字节写入，已逐项对 A7R3A `av-cam.bin` 验证：
  `0x639c8ff4`、`0x639c9008`、`0x639c9010`、`0x639c9078`、`0x639c9d38`、
  `0x63d421be`、`0x63bdd24c`、`0x63bdd3a4`、`0x6399a9a2`、`0x6399aae0`、
  `0x6396b374`、`0x6399b004`、`0x6399b018`。
- 11 个守卫的 A7R3A 地址（顺序与上游一致）：

| 守卫 | A7R3A VA | 长度 | bits | 期望 |
|---|---|---:|---:|---|
| service selector 1 | `0x640ffea0` | 4 | `0x1F` | 全 0 |
| service selector 2 | `0x641045c0` | 4 | `0x1F` | 全 0 |
| option block 其余字节 | `0x6467bf0a` | 8 | `0x0E` | 按上游 skip `0x0B` 检查，全 0 |
| PGA 周围窗口 | `0x6465cb28` | 8 | `0x01` | skip `0x20`，全 0 |
| gain record | `0x6435c944` | 4 | `0x01` | `0f 00 0f 00` |
| PGA mode | `0x6463687b` | 1 | `0x01` | 0 |
| format override | `0x6465cb34` | 2 | `0x01` | 全 0 |
| PGA flags | `0x64686db4` | 8 | `0x01` | 全 0 |
| total override high | `0x64680822` | 1 | `0x01` | 0 |
| total override low | `0x64680864` | 1 | `0x01` | 0 |
| MXCM force switch | `0x64351f98` | 1 | `0x10` | 0 |

映射依据（不是按常量平移）：

- `gain_rec` 与 `pga_mode` 通过 A7R3A 168 项全局对象表逐索引对齐（A7R3A 表头
  `0x646f9598`）定位对象基址 `0x6435c4c0`、`0x64636866`；对应代码分别在
  `0x63b74ae0` / `0x63b7525a` 与 `0x63b60e36` / `0x63b7ff2c` 等位置以 `+0x484`、
  `+0x15` 访问，与 R3 的字段偏移一致。
- `total_ov_hi/lo` 通过 R3 对应函数及 GOT 偏移定位到 A7R3A 的
  `0x63b74d5c` / `0x63b74d60`，解析 `0x977c`、`0x6554` GOT 偏移得到上述地址。
- `sel_s1/sel_s2` 位于 A7R3A 低地址 BSS 区；该区多个对象指针（含
  `0x640f6f90`、`0x641045f8`）均由 R3 地址统一 `+0x15480` 得到，
  且 `sel_s2` 的内部指针关系 `0x640ef178 → 0x641045f8` 逐项吻合。

### 3.3 FL4 内核逻辑

- `kmod/fl4/fl4.c` 移植了上游 `raw_ov_sync/read/write/anchors_ok/state`、
  `raw_ov_failing_guards`、`do_raw_ov_transition` 与 `raw_ov_control`。
- 使用本地已有的 `fn_probe_kernel_read`、`bytes_equal`、`fn_capable(21)` 与
  `stop_machine()`，没有引入上游的 `fn_probe_read`。
- 写入顺序：PGA → Lim28 → SHD → LGA → MXCM；恢复顺序相反；写前检查锚点、现值与守卫，
  写回读不符时回滚。`QUERY 0x100`、`CHECK 0x101`、`APPLY 0x200|mask`、
  `RESTORE 0x300|bits`。
- `fl4_write_hook()` 已将 `A7R3_LUT_FD_RAW_OV` 加入白名单；`control()` 在 LUT 暂存分支
  之前分派 RAW 命令；`FD_STAT` 与模块加载时只读打印 `raw_ov` / `check` 诊断。
- 只改运行期 RAM 数据，不修补代码、不写 Flash；卸载或断电恢复。

## 4. 其它 v3.6.2 改动的 A7R3A 边界

- **PR #36**：本地 FL4 的 BULB14 自 v3.6.1 起已使用 ARM 入口和不置 Thumb 位的
  `build_movwt_jump`，因此已具备同样的 ARM 入口修复，无需再套上游 Thumb-bit helper。
- **`91da6e2` 的 SDK_EXT_VER/设备扩展与删除弹窗守卫**：已并入；`pb_wave` 的删除弹窗
  守卫保留。
- **`91da6e2` 的 IndexPb 触摸/滑动增强**：上游依赖 R3 v3.10 的
  `viewUnified3.so` / `viewUnified5.so` 及其硬编码 vtable。A7R3A fw1.00 的本地库集合
  没有这两个库，因此 `A7R3A_BUILD` 下仍不安装该组 R3 视图钩子；这部分 UI 增强在
  A7R3A 上**未启用**，不能宣称与 R3 完全等价。
- A7R3A 的 IndexPb 25-up 回退改为直接解析 `libbackup.so` 的 `Backup_read`
  （`base + 0x1205`，A7R3A 已验证导出），避免引入 `dlsym` 强未定义符号；非 A7R3A
  构建仍保留上游 `dlsym` 路径。

## 5. 构建与离线验证

最终构建产物：

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `build/addon_lut.so` | 3,006,712 B | `5a0f1a699e6a14eeacf45bcfb240e0c20faa6a4a615736d9e79fe19907c2d5b0` |
| `build/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 55,952 B | `a1867c1e58c84102204694452d2c3c15a39174505ad92224cc95ef0ace962dfa` |
| `prebuilt/a7r3_laea5_af_r3a.ko` | 5,040 B | `542d351da92eb1e98c1d77aa4c836746697c0e23e862070d4300025283aacfe8` |

- addon：强未定义符号 0，弱引用 5；`check_aspect43_fix.py`、`check_liro_fix.py`、
  更新后的 `tools/check_v361_carry.py` 全部通过。
- FL4：`ET_REL`、`EM_ARM`、`e_flags=0x05000200`，`.text=27,016 B`、`.bss=336,096 B`；
  RAW 相关 `raw_ov_control` / `do_raw_ov_transition` 等符号存在；无新增强未定义内核符号
  （仅有既有的 `printk` / `kallsyms_lookup_name` / `stop_machine` / `on_each_cpu`）。
- 离线验证：17 个锚点、4 个 GOT 目标、5 个数据字节（MXCM 在构造前为 0，运行期原厂为
  `0x14`）、31 字节描述符尾、11 个守卫地址均已写入并在 A7R3A `av-cam.bin` 上复核。
- LA-EA5 内核未变，仍是已构建的 5,040 B 版本。

## 6. SD 写入记录与验收待办

- 写前备份：`E:\A7R3A\persist-backups\pre-v362-inject-20261230-203402\A7R3EXT`；
  16 个文件逐一 SHA-256 校验一致。
- 写入过程中发现根 `build/a7r3_fl4_r3a.ko` 仍是旧的 v3.6.1 51,924 B 模块；在**未冷启动**
  状态下同步新 FL4 后，将 A 槽重写为 `seq=13`（第一次写入的 A 槽 `seq=12` 被覆盖）。
  最终内容：
  - A 槽：`seq=13`，plugin 3,006,712 B，FL4 55,952 B，manifest digest
    `fbf3a9cb1a329501`；
  - B 槽：`seq=11`，plugin 2,978,060 B，FL4 51,924 B，未改动；
  - `STATE.BIN` 仍为 `OK slot=B seq=11`，SHA-256
    `f800dc284959328409eddc0f19c7ce334ed7ca0ff059743680cff862dd523b13`，未写 `DISABLE`；
  - 已执行 `Write-VolumeCache -DriveLetter G`。
- 待用户执行：断开 USB、关机、拔电池≥10 秒、装回开机后重新连接 USB，随后以只读日志读取
  验证 `STATE=OK slot=A seq=13`、`SDK_PORT_UPSTREAM=v3.6.2`、
  `SDK_EXT_VER=V2.24-dev`、`SDK_RAW_OV_READY=0x10000`，并检查 kernel/FL4 的
  `raw_ov` / `check` 诊断与 RAW 菜单开关日志（`SDK_RAW_OV_SET=...`）。
- 真机功能验收：分别切换五项 RAW 旁路并拍摄 RAW，重点确认没有把相机卡死、无
  `SDK_FAULT`/`RT_MISS`，再比较旁路前后 RAW 像素与关闭恢复。现有 B 槽保留回退路径。
