# NOTICE — 主要移植来源、历史参考与第三方声明

A7R3A 拓展菜单 V2.25 是一个**独立、非官方**的第三方开源项目，面向
ILCE-7RM3A（fw 1.00 / build `37161_01.2021032401`），只写入运行内存，不修改
Sony 固件。本仓库与 Sony、所列项目均无从属或背书关系。

独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：GNU GPL v3（见 [LICENSE](LICENSE)）；原 A7R3A 移植代码中的 MIT
许可与字体授权见 [LICENSE.md](LICENSE.md) 和 `licenses/`。

## 主要移植来源与历史参考

各功能的代码来源、机型改动和独立实现见[功能来源与二次开发指南](docs/FEATURE-ORIGINS.md)。

### 1. 主要移植来源 A7R3 核心菜单与功能

开发分支 V2.26-dev 在以下稳定基线上选择移植同一项目 [v3.7.4](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/tree/7d2bc9a6546d7e177abd44b19b47536d46b6f89e) 的光学景深 HUD、配置及五页菜单，沿用 GPL-3.0。具体改动见 [V2.26 开发记录](docs/PORT-V226.md)。

- 项目：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
- 版本/提交：`v3.7.3`，commit
  `64c4ecb66e65d3f8e01a5141470b4c7f6e703256`
- 许可：**GPL-3.0**
- 本仓库中的使用：`vendor/upstream-src/` 是该 v3.7.3 源码树的 A7R3A 移植分支；
  `local/`、`tools/*latest*.py` 和构建产物的上游部分均源自此项目。
  sd_card/A7R3EXT/MODELS 中的两份鸟类模型来自该上游标签的同名目录，按原文件分发。
  本仓库对原树做了 R3A 偏移、界面、内核 ABI 和稳定性修补；上游版权归原项目
  作者所有，原始许可证和版权声明继续有效。

### 2. A7R3A 早期移植与手机注入流程参考

- 项目：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
- 版本：**V1.80**（发布标签 `V1.80`，commit
  `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12）
- 许可：**GPL-3.0**
- 本仓库中的使用：V2.00 起参考该 V1.80 移植及手机注入流程，沿用的 ILCE-7RM3A 偏移表、RAM 注入
  链路、驱动管理脚本，以及 LUT 用户态、5GHz WiFi、B门 14-bit、STAPLE、实时
  LUT 浮窗等 R3A 侧基础；核心菜单与后续功能主要移植自 A7R3 项目，包括 WB_EXT、PTP RAW 与新的
  FL4 内核 ABI。
- 该参考项目 V1.80 的部分历史源文件带有 MIT 版权声明；这些声明保留在
  [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)。包含 GPL-3.0 上游代码的
  整体发行版仍按 GPL-3.0 分发。

## 第三方素材（独立于上述项目）

- `lut/*.bin`：来自 [YN-error/a7r3-toolkit](https://github.com/YN-error/a7r3-toolkit)
  的 `prebuilt/lut/`，原始来源为
  [dino2048/ZV-E10-Custom-LUT](https://github.com/dino2048/ZV-E10-Custom-LUT)；
  **GPL-3.0**，字节未修改。详见 `lut/NOTICE.md`、`docs/LUT-PACKS.md`。
- `.zplook`（ZPLOOK01）格式兼容的说明参考
  [nolan2628/ZVE10-Plugin](https://github.com/nolan2628/ZVE10-Plugin)（GPL-3.0）；
  本仓库**不随包分发**该项目的示例 `.zplook` 文件。
- `a7r3_lut_view_font.h`、`a7r3_display_cal_font.h`、`a7r3_radial_menu_font.h`、
  `a7r3_focus_bracket_font.h` 中的中文点阵由
  [**Source Han Sans SC**](https://github.com/adobe-fonts/source-han-sans)
  （SIL OFL-1.1）通过 `tools/gen_lut_view_font.py`、`tools/gen_dcal_font.py`、
  `tools/gen_radial_menu_font.py`、`tools/gen_fb_view_font.py` 生成；后两个脚本
  由上游 v3.4 的生成器（v3.3 引入）适配而来。版权归 Adobe 及 Source Han Sans 贡献者所有，许可全文见
  [licenses/SourceHanSans-OFL.txt](licenses/SourceHanSans-OFL.txt)。
- `.toolchain/` 内第三方 Python 包、`host/vendor/`、`host/win_driver/` 的
  libusb / 驱动组件遵循各自附带的许可证文件（见各目录及其 `licenses` 子目录）。

## 固件与相机数据

- 本仓库**不包含** Sony 固件镜像、`av-cam.bin`、`libmpr.so`、相机固件 glibc
  或用于偏移研究的反编译/提取文件；`sysroot/README.md` 说明了如何用用户自己的
  相机转储重新建立本地链接环境。
- 双显（水平仪 + 直方图）运行时载荷不入库、不随发布包分发。注入工具在用户
  本机上只读读取用户相机中的 `viewStlrec.uxc`，由
  `host/gen_dual_hud_payload.py` 在本地生成临时载荷；如果无法生成，该菜单项
  保持置灰。
- 所有补丁仅作用于运行内存（`/tmp_bt` 或进程内存），拔电池/冷启动即恢复。
- **默认流程**只做运行内存补丁，不写 Flash。V2.25 Release 另附一个单独下载、默认不安装的
  **高风险 PC 可选固化包**（`A7R3A-Persist-V2.25-Optional.zip`）；它使用上游固化思路与
  ABI 2 loader 变体、V2.25 addon、配套 FL4 和 DMA，会把加载器写入 `/etc/A7R3PRE.SO` 与
  `/etc/ld.so.preload`；启用干净相机的持久入口还可能需要经另行授权，用官方 `image_drop`
  接口失效 WBI 快照。**错误、兼容性问题、固件不匹配或中途断电可能导致相机无法开机/变砖，
  严重时需服务模式或维修；备份不能保证恢复所有故障。**
- 实机固化成功记录：2026-12-28 使用较早的 `d89bde13…` 插件；2026-12-29 的历史 V2.21
  可选包以 `97c1bb31…`/`6b6c7564…` 组合完成真冷启动（`STATE=OK slot=B seq=3`、`ARMED_RC=0`）；
  2026-12-30 的 V2.22fix 最终 clean addon `5675fd9c…` + FL4 + loader 又从 A 槽 `seq=9`
  完成真冷启动。新 V2.25 可选 ZIP 的安装器整套流程本轮未重新真机重跑。
  V2.20 的 `426be539…`/`1723b6bb…` 等中间组合保留为历史。详细警告、来源、备份与回滚步骤见
  [docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md) 与可选包内文档。历史 V2.21 包仍保留。
  默认一键注入与手机
  APK 不包含、不调用该固化包。

## 商标

Sony、ILCE、BIONZ 等为 Sony Group Corporation 的商标。本项目为独立第三方
修改，与 Sony 无关联，也未获得 Sony 背书。
