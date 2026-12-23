# dist — A7R3A 拓展菜单 V2.10（上游 v3.3 移植版）

| 文件 | 用途 | 大小 | SHA-256（前 16 位） |
|---|---|---:|---|
| `addon_lut.so` | 菜单模块（上游 v3.3 相机端移植；圆盘快捷菜单、双重曝光等） | 1,864,996 B | `fa48f32c95f0c178` |
| `a7r3_fl4_r3a.ko` | FL4 内核模块（4:3 / 视频 H.265 / 扩展长曝 / LUT FD_BANK / BULB14 / STAPLE） | 45,128 B | `7ead79680e5427f6` |

完整校验见 `SHA256SUMS.txt`。`dist\addon_lut.so` 与构建输出 `build\addon_lut.so`
是同一文件。一键注入优先使用 `build\addon_lut.so`，不存在时回退到 `dist\addon_lut.so`；
FL4 内核模块使用仓库根 `prebuilt\a7r3_fl4_r3a.ko`（与 `dist\a7r3_fl4_r3a.ko` 相同）。

## 版本与来源

- 版本：**V2.10**（2026-12-24，上游 v3.3 移植版），ILCE-7RM3A fw 1.00。
- 两个上游项目必须保留署名：
  - [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
    `v3.3`（commit `8edba593eebd1e2dd37880c0605f53574af8b410`），GPL-3.0。
  - [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
    `V1.80`（tag `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`），GPL-3.0。
- 整体许可 GPL-3.0-only；完整上游/第三方声明见 `..\NOTICE.md`、`..\LICENSE.md`。
- 独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>。
- 移植与验证记录：`..\docs\PORT-V33.md`。

## 配套手机端

**A7R3A Injector Mobile 1.2.0**（包名 `com.a7r3a.otg`，versionCode 8）：
`A7R3A-Injector-Mobile-1.2.0.apk`，1,009,187 B，SHA-256
`ac21153c527240912fbffbed9d2d32ea5c14d33a8354ae0860b904da7efffc37`。
APK 内置与本表相同的 V2.10 `addon_lut.so`、FL4 内核模块与 loader。

## 验证状态

- `addon_lut.so` 强未定义符号 0（弱引用 3 个可空）；内核模块与 V2.00–V2.03 相同。
- V2.10 本轮在 ILCE-7RM3A fw 1.00 上实测：扩展菜单进入/切换与选项设置；
  “长按多选择器中央”呼出轮盘、松开中央保持、推摇杆选择/松开执行；Fn 模式
  原逻辑实测正常（MENU/C1~C4 未逐项复测）；实时取景波形浮窗菜单进出无卡顿、
  无旧菜单残留。
- 启动日志确认 v3.3 各模块初始化、LUT 包扫描、双显 V1 载荷与 VDF 钩子挂载。
- 未逐项实机验证：双重曝光实际拍摄、包围对焦侧栏、音频条避让、AI bridge、
  DISP/双显 V2 及其他 v3.3 新增 UI。
- V2.01/V2.02/V2.03 的 LUT 扫描修复保留；上游 v3.3 的 LUT 菜单仍为逐包切换，
  不包含 V1.80 的“全部”合并视图。
- 新增的圆盘/包围对焦字模已从 OFL-1.1 的 Source Han Sans SC 重新生成；强未定义符号检查通过。

## 固化与 Flash 风险

本版**不导入、不编译、不打包、不运行**上游 v3.3 的 persistent-entry / Flash
安装器。该路线会写 `/etc/A7R3PRE.SO`、`/etc/ld.so.preload`，并清零
`/dev/nflasha5` 前 64 字节（关闭 WBI 休眠快照）；它面向 A7R3 v3.10，
**A7R3A 未验证，破坏启动链可能导致相机无法开机/变砖**。本仓库只支持纯 RAM
注入，拔电池即恢复；请勿自行执行上游固化/写 Flash 流程。
