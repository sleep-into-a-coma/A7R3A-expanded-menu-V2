# A7R3A 移植说明（V2.10 · 上游 v3.3）

适用机型：**ILCE-7RM3A（A7R3A）**，fw 1.00 / build `37161_01.2021032401`。\
状态：V2.10 已移植、构建并完成本轮所述范围的实机验证。

## 1. 上游与移植范围

| 角色 | 项目 | 版本/提交 | 许可 |
|---|---|---|---|
| 核心菜单与功能上游 | [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu) | `v3.3`，commit `8edba593eebd1e2dd37880c0605f53574af8b410`（2026-12-23） | GPL-3.0 |
| A7R3A 移植上游 | [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu) | `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`（2026-12-12） | GPL-3.0 |

- 上版基线为 `v3.2-5-g1e1b18d`（commit `1e1b18d3556dff0d730a133c505e3ec34f4ec63d`）；
  V2.10 将核心菜单与功能上游升级到 v3.3 的相机端源码。
- 保留 A7R3A 的已有偏移表、RAM 注入链路、界面/触摸策略、三面 framebuffer
  overlay 修复和 FL4 内核 ABI；FL4 内核模块与 V2.00–V2.03 相同。
- 只移植上游相机端功能。上游 desktop 应用与 persistent-entry / Flash 安装器
  **不导入、不编译、不打包**。实验性 probe 入口、`a7r3_ttrack` 内核模块/数据和
  touch-track 源码随上游源码树保留在 `vendor/upstream-src`，但不参与本版构建、
  不加载，也不进入 `addon_lut.so` / APK。

## 2. 上游 v3.3 合并内容

- 机内 JPEG 双重曝光（`a7r3_double_exp.c`、`a7r3_sw_jpeg.c`）及其子菜单。
- 圆盘快捷菜单（`a7r3_radial_menu.c`）及新的圆盘快捷键设置。
- 包围对焦侧栏视图（`a7r3_focus_bracket_view.c`）。
- 音频电平条自动避让（`a7r3_audio_pos.c`，VU2 vtable 槽位 80）。
- DISP 状态模块（`a7r3_disp_state.c`）、AI bridge（`a7r3_ai_bridge.c`）等新模块。
- 实时取景示波器 V2、VDF 同步显示路径、TextSprite 链式重写及新字模。
- 本轮实际验证范围见第 5 节；未逐项验证的功能不代表已确认可用。

## 3. A7R3A 移植工作

- v3.3 引入的新运行时符号继续通过 `tools/rt_map.json`、`tools/carry_map.json`
  和 `tools/rebase_latest.py` 解析并改写；构建结果强未定义符号为 0。
- 音频电平条 VU2 vtable 槽位映射到 A7R3A 时增加了原函数地址的 fail-closed
  校验；槽位不匹配时不会安装该钩子。
- 保留了 A7R3A 本地 A7R3A 入口、内存/偏移/`local/` 覆盖和既有 LUT、内核 ABI、
  触摸与界面修改。v3.3 的布局/资源折叠与本地 `a7r3_lv_wave.c` 的 A7R3A
  overlay 差异按兼容优先原则合并。
- `a7r3_ttrack`、实验性 probe 入口与 touch-track 模块未纳入构建（源码保留在
  `vendor/upstream-src`）。
- 上游 v3.3 新增的圆盘/包围对焦字模原本由微软雅黑生成；本版按项目既有规范
  改用 **OFL 思源黑体**重新生成，并新增：
  - `tools/gen_radial_menu_font.py`
  - `tools/gen_fb_view_font.py`

## 4. A7R3A 兼容修复

### 4.1 通用浮窗退回 present-hook 路径

v3.3 新增在 `SetEntry_OsdImageSizeInfo` 的 VDF pre-flip 钩子中绘制通用浮窗。
A7R3A 的本地浮窗是非 fast 路径、需要写 `flipA/flipB/Morton` 三面；启用该
pre-flip 路径后，实时波形浮窗开启时进入/退出菜单会造成整机数秒无响应。

本版：

- 通用浮窗在 VDF 钩子中不再执行 `ov_pre_flip`；
- 仍保留 VDF 钩子给 ghost / panel / toast；
- 通用浮窗回到 V2.03 的 `ov_pre_ioctl` + `ov_tick(1)` present-hook 路径，
  并恢复对 `0xc0048211` / `0xc0048212` 的处理，保持 A7R3A 三面绘制。

因此 v3.3 的 VDF 1:1 通用浮窗同步在本分支被有意旁路；波形浮窗仍正常显示，
菜单进入/退出恢复顺畅。

### 4.2 波形浮窗底图稳定延时

原生菜单/侧栏关闭后，相机过渡动画期间仍会保留旧 UI 像素。若波形浮窗立即
重新显示，会把这些旧像素保存为 underlay；之后呼出圆盘隐藏浮窗时，旧菜单
画面会重新出现。

`a7r3_lv_wave.c` 现对菜单、Fn/WB 菜单、LUT/校色面板、双曝光浏览器、圆盘
菜单和波形自身使用 `LV_UI_SETTLE_MS = 400ms` 的稳定延时：这些 UI 关闭后
波形浮窗延迟 400ms 再重建底图。该修复同时覆盖圆盘关闭后的底图采集。

### 4.3 DISP 直方图移位重试限制

v3.3 的 `a7r3_disp_state.c` 会反复尝试改写 `master_camera.uxc` 的直方图位置；
A7R3A 上该模式没有匹配（日志无 `SDK_HIST_SHIFT`），原逻辑会每 500ms 无限
重读 `/proc/self/maps`。本版保留安装时尝试和最多 4 次短重试，之后记录
`SDK_HIST_NO_MATCH` 并停止；DISP 状态跟踪与双显 V1 载荷不受影响。

### 4.4 圆盘菜单“长按多选择器中央”

- 圆盘快捷键选项由 7 项扩展为 8 项，新增值 7：
  **“长按多选择器中央”**。
- 物理键码取自固件 `libObj.so` 的 OSAL 名表：
  `KEY_TACT_MULTI_SELECTOR_ENTER_WITH_5WAY_KEY = 0x70F8`；
  `0x1AC`（`KEY_TACT_ENTER`）是控制轮中央按钮，不能混用。
- 5 向摇杆按住中央时不能同时输出方向，因此该模式使用：
  长按中央呼出 → **松开中央后轮盘保持** → 推摇杆选择 → **松开摇杆执行**；
  未推方向时短按中央关闭。
- 圆盘打开时若通过控制轮已选中扇区，松开中央仍按原有“松开快捷键执行”
  语义执行；控制轮选择保留。
- Fn/MENU/C1~C4 模式仍为原来的按住快捷键、选择、松开执行。配置冲突判断
  已区分“圆盘模式 7 = 多选择器中央”与 EV 长按中的 `AEL = 7`，不会互相清除。

### 4.5 字模授权修正

上游 v3.3 的 `gen_radial_menu_font.py` / `gen_fb_view_font.py` 使用 Windows
微软雅黑。本版新增的两个生成器改为使用 SIL OFL-1.1 的 Source Han Sans SC，
并重新生成：

- `vendor/upstream-src/modules/a7r3_radial_menu_font.h`
- `vendor/upstream-src/modules/a7r3_focus_bracket_font.h`

字模头文件已写明 OFL 版权声明；生成命令见根 README。

## 5. 本轮验证范围

**已在 ILCE-7RM3A fw 1.00 上实测：**

- 扩展菜单（第 7 类）进入、切换与设置项选择；
- “长按多选择器中央”长按呼出、松开中央保持轮盘、推摇杆选择并松开执行；
- Fn 模式原有的选择/松开执行逻辑（MENU/C1~C4 走同一未改动路径，本轮未逐项复测）；
- 实时取景示波器/波形浮窗在菜单进出时无卡顿，退出设置菜单后立刻呼出
  圆盘不再出现旧菜单画面残留；
- 启动日志确认 v3.3 各模块初始化、LUT 包扫描、双显 V1 载荷和 VDF 钩子挂载。

**已编入并启动初始化，但本轮未逐项实机验证：**

- 机内 JPEG 双重曝光的实际拍摄、合成、隐藏键与浏览器流程；
- 包围对焦侧栏视图的实际界面与操作；
- 音频电平条避让的实际位移效果；
- AI bridge 的实际功能；
- DISP/双显 V2 新行为（V2 载荷未移植，见下）；
- 实时取景示波器的全部 V2 档位、显示校准/LUT 视图的新增细节及
  VDF ghost/panel 新视觉行为。

## 6. 已知限制与风险

- **不支持固化/常驻入口。** 上游 v3.3 的 persistent-entry/Flash 安装器会写
  `/etc/A7R3PRE.SO` 与 `/etc/ld.so.preload`，并清零 `/dev/nflasha5` 前 64 字节
  以关闭 WBI 休眠快照。该能力面向 A7R3 v3.10，**A7R3A 未验证**；修改内部
  Flash/启动链有导致相机无法开机或变砖的风险。本仓库不导入、不编译、不打包、
  不运行该路线；当前及所有可用功能均为纯 RAM 注入，拔电池即恢复。
- **双显 V2 未移植。** 注入器仍使用 V1 双显载荷生成路线；上游 v3.3 的 V2
  载荷生成器未适配 A7R3A。`disp_state` 在 A7R3A 上找不到直方图改写模式，
  最多重试 4 次后记录 `SDK_HIST_NO_MATCH`。
- **通用浮窗 VDF 同步旁路。** 见 4.1；这是为避免 A7R3A 菜单卡顿而做的兼容
  取舍，非完整上游行为。
- **其它 v3.3 新功能未逐项验证。** 见第 5 节。
- **触摸追踪 / ttrack 未移植。** 上游 v3.3 的 `a7r3_ttrack` 内核模块、touch-track
  用户态与 probe 入口未参与构建，本版不提供相应触摸追踪增强。
- 沿用 V2.00 的其它限制：5GHz 仅旧版六档信道切换、快门音效不挂起原厂音、
  扩展长曝需关闭静音拍摄并使用单张驱动、上游新 SDIO/高清图传未移植。
- 仅适用于 ILCE-7RM3A fw 1.00；不要使用 A7R3 的偏移、内核或固化工具。

## 7. 产物

| 文件 | 大小 | SHA-256 |
|---|---:|---|
| `dist/addon_lut.so` | 1,864,996 B | `fa48f32c95f0c178217257794f0f19d61a2d321f28389e32b20babc9c43e2364` |
| `dist/a7r3_fl4_r3a.ko` / `prebuilt/a7r3_fl4_r3a.ko` | 45,128 B | `7ead79680e5427f6ed3624ba96b6eac2771d5c182edafb9aa5c980e53e931888` |
| 手机端 APK `A7R3A-Injector-Mobile-1.2.0.apk` | 1,009,187 B | `ac21153c527240912fbffbed9d2d32ea5c14d33a8354ae0860b904da7efffc37` |

`addon_lut.so` 强未定义符号 0（弱引用 3 个可空）。手机端版本为
**A7R3A Injector Mobile 1.2.0**（`com.a7r3a.otg`，versionCode 8），内置与本
表相同的 `addon_lut.so`、FL4 内核模块和 loader。
