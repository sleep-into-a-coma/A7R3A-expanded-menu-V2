# NOTICE — 两个上游项目与第三方声明

A7R3A 拓展菜单 V2.20 是一个**独立、非官方**的第三方开源项目，面向
ILCE-7RM3A（fw 1.00 / build `37161_01.2021032401`），只写入运行内存，不修改
Sony 固件。本仓库与 Sony、两个上游项目均无从属或背书关系。

独立仓库：<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>  
整体许可：GNU GPL v3（见 [LICENSE](LICENSE)）；原 A7R3A 移植代码中的 MIT
许可与字体授权见 [LICENSE.md](LICENSE.md) 和 `licenses/`。

## 两个上游项目（重点署名）

### 1. 核心菜单与功能上游

- 项目：[Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)
- 版本/提交：`v3.4`，commit
  `64902c8747856ae42a625230e4c238352fc3fff5`
- 许可：**GPL-3.0**
- 本仓库中的使用：`vendor/upstream-src/` 是该 v3.4 源码树的 A7R3A 移植分支；
  `local/`、`tools/*latest*.py` 和构建产物的上游部分均源自此项目。
  本仓库对原树做了 R3A 偏移、界面、内核 ABI 和稳定性修补；上游版权归原项目
  作者所有，原始许可证和版权声明继续有效。

### 2. A7R3A 移植上游

- 项目：[1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu)
- 版本：**V1.80**（发布标签 `V1.80`，commit
  `f026721553eaf3b7159a0389c43afd885fa220d2`，2026-12-12）
- 许可：**GPL-3.0**
- 本仓库中的使用：V2.00 起继续沿用该 V1.80 移植的 ILCE-7RM3A 偏移表、RAM 注入
  链路、驱动管理脚本，以及 LUT 用户态、5GHz WiFi、B门 14-bit、STAPLE、实时
  LUT 浮窗等 R3A 侧基础；并在其上合入上游 v3.4 菜单、WB_EXT、PTP RAW 与新的
  FL4 内核 ABI。
- 该上游 V1.80 的部分历史源文件带有 MIT 版权声明；这些声明保留在
  [licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt)。包含 GPL-3.0 上游代码的
  整体发行版仍按 GPL-3.0 分发。

## 第三方素材（不属于上述两个代码上游）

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
- 本版**不导入、不编译、不打包、不运行**上游 v3.4 的 persistent-entry / Flash
  安装器。该路线会写 `/etc/A7R3PRE.SO`、`/etc/ld.so.preload` 并清零
  `/dev/nflasha5` 前 64 字节（关闭 WBI 休眠快照）；它面向 A7R3 v3.10，
  **A7R3A 未验证，破坏启动链可能导致相机无法开机/变砖**。

## 商标

Sony、ILCE、BIONZ 等为 Sony Group Corporation 的商标。本项目为独立第三方
修改，与 Sony 无关联，也未获得 Sony 背书。
