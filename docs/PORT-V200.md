# A7R3A 移植说明（V2.00 正式版 · 上游 v3.2）

日期：2026-12-19  
目标机型：**ILCE-7RM3A（A7R3A）fw 1.00 / build `37161_01.2021032401`**  
独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：**GPL-3.0-only**（见根目录 `LICENSE`、`LICENSE.md`、`NOTICE.md`）

**最终状态：V2.00 正式版已在目标机上完成实机运行与用户验收。**

## 1. 两个上游项目

| 角色 | 项目 | 引用 | 许可 |
|---|---|---|---|
| 核心菜单/功能上游 | [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu) | `v3.2-5-g1e1b18d`，commit `1e1b18d3556dff0d730a133c505e3ec34f4ec63d`（2026-12-15） | GPL-3.0 |
| A7R3A 早期移植参考 | [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu) | 标签 `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`（2026-12-12） | GPL-3.0 |

V2.00 将上游 v3.2 的原生 Tab7 菜单与功能移植到 R3A，同时沿用 A7R3A V1.80 的
R3A 偏移表、RAM 注入链路、驱动自动化，以及 LUT/WiFi/B门/STAPLE/LUT 浮窗等
R3A 侧基础。两个项目的版本、版权与许可都在根目录 [NOTICE.md](../NOTICE.md)
中明确标注。

## 2. 本版做了什么

- 菜单升级为上游 v3.2 的 **4 主页 + 7 个原生二级菜单**；菜单触摸、相册/实时取景、
  LUT 用户态与实时浮窗等使用上游 v3.2 代码。
- **新 FL4 内核模块**（45,128 B，`e_flags=0x05000200`，ARM 模式）补齐此前置灰的
  能力：原生 4:3 画幅、视频增强/H.265、扩展长曝档位、LUT ABI v3
  （`FD_BANK=0x7E65`、新影调模式/PP 叠加相关标志）；保留 BULB14 14-bit 与 STAPLE。
- 4:3 通过内核 SA aspect/BaseCrop/BackupRead 虚拟化 + 真实 R3A 用户态/网格实现；
  视频增强视频钩子已按 H.265 支持分组，实测支持上游验证过的 4K30/25p、1080p60/50p。
- 修复：单卡 LUT 扫卡死锁；LUT 设置页过期菜单指针崩溃；Framebuffer 覆盖层黑像素/
  残留；伪色透明区域尺寸；原生绘制覆盖造成的彩色背景花屏；实时取景示波器延迟。
- 长按按键调 EV 与“屏蔽物理曝光波轮”解耦，长按项不再因物理拨盘屏蔽关闭而置灰。
- 恢复 `CONFIG.CFG` 加载、自动保存与手动保存；移除配置跳过和测试门控。
- 开源合规：`a7r3_lut_view_font.h` 与 `a7r3_display_cal_font.h` 由 SIL OFL-1.1
  的 **Source Han Sans SC** 重新生成，不再包含微软雅黑点阵；生成脚本在
  `tools/gen_lut_view_font.py`、`tools/gen_dcal_font.py`。
- 新增 `local/core/a7r3_rt.c` 运行时 ELF 符号解析器（函数/GOT/PLT）；解析失败
  返回 0，相关功能 fail-closed。

## 3. 构建管线

```text
vendor/upstream-src   （上游 v3.2 基线 + 已合入的 A7R3A 修补）
        │  tools/rebase_latest.py 重写地址
        ▼
build/src              （按 R3A offset/carry/rt 表重写）
        │  tools/port_patches_latest.py + local/ 覆盖
        ▼
build/addon_lut.so     （build.ps1，Zig cc freestanding ARM）
```

- 偏移表：`tools/offsets_r3a.json`、`tools/carry_map.json`、`tools/rt_map.json`；
- A7R3A 补丁：`tools/port_patches_latest.py`、`local/core/`、`local/modules/`；
- ABI 同步：`build.ps1` 将 `kmod/fl4/fl4_abi.h` 复制为 `build/src/kmod/a7r3_fl4_abi.h`；
- 内核模块：`kmod/fl4/`，`kmod/fl4/build_zig.ps1` 用同一 Zig 工具链构建，不依赖
  ARM GCC。原 `kmod/fl4/build.cmd` 保留为 ARM GCC 参考路径。

运行时解析器的 R3A/R3 区别、重定位/虚表证据与历史实验记录见
`docs/DEVLOG.md`、`docs/FL4-R3A.md`、`docs/VIDEO-R3A.md`、`docs/ASPECT-R3A.md`。
V1.80 之前的多产物/门控实验流程属于历史，V2.00 已统一为单一
`build/addon_lut.so`；当前功能矩阵见 [FEATURE-MATRIX.md](FEATURE-MATRIX.md)。

### 3.1 FL4 内核 ABI 与用户态

- 内核模块通过已核验的 5 个 hook 站点写入内存；LUT 使用 `FD_BANK` 等新命令，
  包含 profile 分类、target 匹配、相对 gamma（129/177 段）与 PP 叠加路径。
- 4:3 使用 R3A 的 SA aspect/BaseCrop/BackupRead 虚拟化；视频增强使用 H.265
  编解码与分组钩子；长曝使用新的 LEXP 命令集。
- 用户态模块在安装前核对 ABI/地址/符号；未就绪项在菜单中置灰并 fail-closed，
  不会向内核发送未识别命令。

### 3.2 单卡 LUT 扫描死锁修复

- V2.00 启动不扫描 SD 卡，只读取 `/tmp_bt` 的 RAM 包；SD 只在菜单
  「刷新 SD 卡 LUT 包」时扫描。V2.03 起改为在插件初始化时执行同样的 SD 扫描，
  手动刷新仍保留。
- 扫描按 `fsys` 挂载位图从 A: 开始，记录失败盘符，避免对不存在的盘重复
  `get_drv()`；扫描所有已挂载盘并合并，单卡只放一张卡即可。
- 日志锚点：`SDK_LUT_DRIVES= / SDK_LUT_TRY= / SDK_LUT_BADDRV= /
  SDK_LUT_LOADED= / SDK_LUT_PACKNUM=`。

### 3.3 覆盖层修复

- `a7r3_fb.c` 的 panel/toast/overlay 分别保存 `flipA/flipB/Morton` 三面底图，
  隐藏时按面恢复，避免跨面黑像素。
- 示波器 overlay 非透明像素整块重写；`0` 像素保留原生内容，伪色透明区域
  不改变覆盖尺寸。
- 实时取景示波器改为在原生绘制之后重绘（与回放同路径）；完整性检查从“检测
  被清成 0”改为比较 64 个采样点的三面像素，被原生覆盖即重绘。
- 高频 TAB7/PB/触摸/手势诊断日志已移除，降低 UI 与示波器延迟。

## 4. 功能状态与已知限制

最终功能列表和实机验收项见根目录 [README.md](../README.md)。结构性限制：

- **双显运行时载荷不入库、不分发**：`host/gen_dual_hud_payload.py` 在用户本机
  按只读方式读取用户相机的 `viewStlrec.uxc`（或用户自备副本）生成临时载荷；
  无法生成时该菜单项保持置灰。
- **快门音效**：R3A 的 6 个 `ObjSystemSound` 挂起/恢复槽位未解析，已强制置 0；
  不挂起原厂快门音，自定义 ADF 音效路径可用。
- **5GHz WiFi**：仅旧版六档信道切换；上游 v3.2 的 SDIO 聚合/高清图传未移植。
- **LUT**：V2.03 起插件初始化时自动扫 SD；也可在 LUT 页面手动“刷新 SD 卡 LUT 包”。
  支持 ZVLOOK01（`.bin`）和 ZPLOOK01（`.zplook/.zpl`）；`.zplook` 示例不随分发。
- **扩展长曝**：需关闭静音拍摄并设置为单张驱动；否则可能退回原生 BULB。
- **手机注入器**：V2.00 正式包以 Windows 一键注入为准；移动端仍为旧版路线。
- 仅支持 ILCE-7RM3A fw 1.00；不要替换为 A7R3 的内核/偏移文件。
- dmesg 中 `Unhandled prefetch abort: breakpoint debug exception` 是相机启动
  原有日志，历史各版本均可见；与本项目补丁无关。

## 5. 实机验证与最终产物

- 最终用户验收（fw 1.00）：触摸、H.265 视频组（4K30/25p、1080p60/50p）、
  原生 4:3、实时取景遮罩、扩展长曝、新 LUT 设置、相册/实时取景示波器及
  浮窗性能/残留/伪色、长按按键调 EV。
- 正式版启动实测加载既有 `CONFIG.CFG`：`SDK_CFG_LOAD=0x39`。
- 内核模块最终构建加载 5/5 hook；`e_flags=0x05000200`。
- 已移除：调试标记/测试包、`addon_nocfg` 配置拦截/跳过、`addon_dry`、
  `addon_notouch`、长曝逐事件诊断日志、高频 TAB7/PB/手势/触摸日志、
  内核 LUT bank 诊断 printk、调试日志循环。
- 最终产物：

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 1,281,864 B | `f55a0dde9423ae89fabf51e9442e684564a50beaaf62500d508690d66c3a8331` |
| `dist/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 45,128 B | `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888` |

`addon_lut.so`：ARM ET_DYN，`e_flags=0x05000200`，强未定义符号 0，弱引用 3 个
（`pthread_create` / `signal` / `pthread_exit`，允许可空）。内核模块为 ARM
ET_REL，同样 `e_flags=0x05000200`。主机侧运行时解析器曾用 R3 v3.10 库完成
42 个映射 + 手工 GOT/PLT/缺失符号共 60/60 自测；R3A 静态偏移来自 V1.80 旧表
与后续按 R3A 库核实的结果。

## 6. 升级与构建

- 旧版 `A7R3EXT\CONFIG.CFG` 如保存了关闭状态，升级后若触摸/双显等看起来
  没生效：删除该文件，或执行“恢复全部默认设置”后重新开启需要项。
- 一键注入使用 `prebuilt\a7r3_fl4_r3a.ko`（最终 V2.00 内核）与
  `dist\addon_lut.so`；不要换成上游 R3 的 `a7r3_fl4.ko`。
- 不要在同一开机周期重复注入；模块写入 `addon_live` 并拒绝叠加。
- 构建：

```powershell
python -m ziglang version
.\build.ps1
.\kmod\fl4\build_zig.ps1 -Out .\prebuilt\a7r3_fl4_r3a.ko
```

`sysroot` 固件 glibc 库不随仓库分发；没有它们时以 freestanding 方式链接，
要求强未定义符号为 0。`build/src` 是构建中间目录，不入库。字模重新生成：

```powershell
python tools\gen_lut_view_font.py --font-bold <Bold.otf> --font-regular <Regular.otf>
python tools\gen_dcal_font.py   --font-bold <Bold.otf> --font-regular <Regular.otf>
```

## 7. 许可、来源与致谢

- 根目录 [README.md](../README.md) 开头列出的两个上游项目是本项目的基础：
  **Kevin2651486613/a7r3-ram-extension-menu** v3.2 与
  **1219864497a-tech/A7R3A-expanded-menu** V1.80，均为 GPL-3.0。
- 本仓库与二进制整体按 **GPL-3.0-only** 分发；组件、原 MIT 声明、字体 OFL、
  第三方 LUT 数据与第三方工具链许可见 [LICENSE.md](../LICENSE.md)、
  [NOTICE.md](../NOTICE.md)、[licenses/](../licenses/)。
- 第三方 LUT 包来自 YN-error/a7r3-toolkit ← dino2048/ZV-E10-Custom-LUT
  （GPL-3.0）；`.zplook` 格式参考 nolan2628/ZVE10-Plugin，但不分发其示例包。
- 不分发任何 Sony 固件、固件库、`av-cam.bin`、`libmpr.so` 或双显运行时载荷。
  所有修改只在 RAM 中生效，拔电池即恢复。
