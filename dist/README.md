# dist — A7R3A 拓展菜单 V2.00 正式版

| 文件 | 用途 | 大小 | SHA-256（前 16 位） |
|---|---|---:|---|
| `addon_lut.so` | 菜单模块（上游 v3.2 原生 Tab7，4 主页 + 7 二级菜单） | 1,281,864 B | `f55a0dde9423ae89` |
| `a7r3_fl4_r3a.ko` | FL4 内核模块（4:3 / 视频 H.265 / 扩展长曝 / LUT FD_BANK / BULB14 / STAPLE） | 45,128 B | `7ead79680e5427f6` |

完整校验见 `SHA256SUMS.txt`。`dist\addon_lut.so` 与构建输出 `build\addon_lut.so`
是同一文件。一键注入优先使用 `build\addon_lut.so`，不存在时回退到 `dist\addon_lut.so`；
FL4 内核模块使用仓库根 `prebuilt\a7r3_fl4_r3a.ko`（与 `dist\a7r3_fl4_r3a.ko` 相同）。

## 版本与来源

- 版本：**V2.00 正式版**（2026-12-19），ILCE-7RM3A fw 1.00。
- 两个上游项目必须保留署名：
  - [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
    `v3.2-5-g1e1b18d`（commit `1e1b18d3556dff0d730a133c505e3ec34f4ec63d`），GPL-3.0。
  - [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
    `V1.80`（tag `V1.80`，commit `f026721553eaf3b7159a0389c43afd885fa220d2`），GPL-3.0。
- 整体许可 GPL-3.0-only；完整上游/第三方声明见 `..\NOTICE.md`、`..\LICENSE.md`。
- 独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>。

## 最终验证

- 新内核模块加载 5/5 hook；addon_lut.so 强未定义符号 0。
- 最终构建在 ILCE-7RM3A fw 1.00 上实机验收；启动加载既有配置
  （`SDK_CFG_LOAD=0x39`）。
- 特性状态见根目录 `README.md`、`docs\PORT-V200.md`、`docs\FEATURE-MATRIX.md`。
- 配置加载/保存、LUT 手动扫卡、双显运行时载荷要求等注意事项见根目录 README。
