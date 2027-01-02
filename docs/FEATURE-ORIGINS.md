# 功能来源与二次开发指南

A7R3A V2 由本仓库独立维护。项目按 ILCE-7RM3A 固件 1.00 的实际需求选择功能，分别评估兼容性、风险和维护成本，独立安排版本及验收。R3 发布新版本时，先列出要采用、暂缓和跳过的改动。

## 如何读这份记录

- **R3** 指 [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu)。V2.25 的主要代码对照点为 [v3.7.3 · 64c4ecb](https://github.com/Kevin2651486613/a7r3-ram-extension-menu/tree/64c4ecb66e65d3f8e01a5141470b4c7f6e703256)。表中的 R3 版本标记可核对的移植基线，未追溯首发作者时不推断首创。
- **早期 A 版** 指 [1219864497a-tech/A7R3A-expanded-menu V1.80 · f026721](https://github.com/1219864497a-tech/A7R3A-expanded-menu/tree/f026721553eaf3b7159a0389c43afd885fa220d2)。它提供早期机型适配和手机注入流程参考。沿用的具体代码逐项注明。
- **独立实现** 只列本项目有证据的新增部分。移植、适配、参数重定位和已有代码的修复均保留原来源。“—”表示没有单独主张原创。混合来源逐层列出，无法核清时写“待考”。原版权、许可及素材来源见 [NOTICE](../NOTICE.md)。
- [功能矩阵](FEATURE-MATRIX.md) 记录实测边界。以下以 V2.25 为稳定基线，开发项另标。末列对应 [菜单源码](../vendor/upstream-src/modules/a7r3_native_tab7.c) 的 `g_…_props` 中间部分，历史编号不代表当前页码。

## V2.26-dev 开发项

参见[移植记录与验收步骤](PORT-V226.md)。以下项目仅做离线验证。稳定版四页在此分支重新分组，原有功能的来源继续见下表。

| 功能 | 来源 | 本仓库改动与证据 | 独立实现 | 菜单标识 |
|---|---|---|---|---|
| 五页分组、中英文页名 | R3 v3.7.4 · 7d2bc9a | 保留 A 版入口，检查各页行数、景深位置和 AED 动态行 | 五页结构回归检查 | page5 |
| 光学景深 HUD 总开关 | R3 PR #46 · e3757f8 | A 版入口、取景刷新、卸载和配置恢复，默认关 | 任一字段读取不完整即撤下旧读数，编写模拟测试 | sub_dof_root dof_en |
| 位置和样式 | R3 PR #46 | 接入本机三份底图备份，保留原版上下位置和两种样式 | 504 种布局的主机测试 | dof_pos dof_style |
| 焦距及 S35 标记 | R3 PR #46 | 与 A 版陀螺仪模块的焦距及裁切字段交叉核对 | — | dof_focal |
| 对焦距离 | R3 PR #46 | 核对 A 版距离结构及字段偏移 | — | dof_dist |
| 景深范围 | R3 PR #46 | 使用本机目标光圈，保留原计算 | 近远界与裁切对照测试 | dof_range |
| 超焦距 | R3 PR #46 | 保留原公式，适配本机镜头和光圈读数 | 已知参数回归测试 | dof_hyper |
| 放大倍率 | R3 PR #46 | 定位 A 版倍率字段并与焦距同批读取 | — | dof_mag |
| 景深标尺 | R3 PR #46 | 保留原绘制算法，接入本机叠层及隐藏恢复 | — | dof_bar |

版本显示沿用下表版本页，以本机版本头显示 V2.26-dev。配置模块在原有保存逻辑中增加四个 R3 键，详见移植记录。

## 拍摄、镜头与识别

| 功能 | 来源 | 本仓库改动与证据 | 独立实现 | 菜单标识 |
|---|---|---|---|---|
| 拍摄增强分组 | R3 | 保留原生二级菜单，移植入口见 [V3.3](PORT-V33.md) | — | grp_shoot_root |
| 原生 4:3 | R3 | 适配 A 版裁切与缓存，启动时延迟重建，手动切换即时生效。[记录](ASPECT-R3A.md) | — | p4_aspect43 |
| B 门 14-bit | 早期 A 版、R3 | 沿用本机用户态，V2.25 更换尾部修复并移除旧跳板。[记录](UPSTREAM-V373-PORT.md) | — | p4_bulb14 |
| 扩展长曝 | R3 | 接入 A 版 FL4 LEXP 命令。[FL4](FL4-R3A.md) | — | p4_lexp |
| STAPLE 追踪 | 早期 A 版、R3 | 适配本机接口，写锁繁忙时保留上次验证状态。[记录](V2.22fix-RELEASE.md) | — | p4_staple |
| 插灯曝光模拟 LIRO | R3 | 重建本机转换表，关闭后等待退出菜单再恢复。见 `d6d9a68` | — | p4_liro |
| LA-EA5 增强 | R3 v3.6.1、v3.7.3 | 适配独立模块并增加写后复查与失败恢复。见 `c8b5430`、`3caa865` | — | p4_laea5 |
| 10MP 像素合并 | R3 v3.6.1 | 定位本机 libObj 入口，输出尺寸和相位待验。[记录](UPSTREAM-V361-PORT.md) | — | p4_pbin |
| AED 加速 | R3 v3.7.3 | 核对 A 版六处原始内容，配套本机模块。[记录](UPSTREAM-V373-PORT.md) | — | p4_aed_boost |
| AED 模型扫描、鸟类识别 | R3 v3.7.3 | 接入卡上模型目录，两份模型原样沿用。[文件清单](UPSTREAM-V373-PORT.md) | — | p4_aed_model |
| AF 区域限制 | R3 v3.7.3 | 接入本机入口、配置掩码与浮窗互斥。见 `3caa865` | — | p4_af_limit |
| 包围对焦、侧栏与快捷键 | R3 v3.3 | 使用本机运行时解析，保留方向、步长及返回设置。[记录](PORT-V33.md) | — | sub_fb_root fb_start fb_shots fb_step fb_dir fb_grp fb_ret fb_hud fb_key fb_open |
| JPEG 双重曝光 | R3 v3.3 | 接入本机菜单、混合、叠影和浏览器，完整拍摄流程待验。[记录](PORT-V33.md) | — | sub_dexp_root dexp_en dexp_blend dexp_ghost dexp_qual dexp_hk dexp_br dexp_clr |
| 视觉自动抓拍 | R3 v3.6.1 | 复用本机取景映射，运行时解析调用。[记录](UPSTREAM-V361-PORT.md) | — | sub_vtrig_root p5_vtrig_mode p5_vtrig_sens p5_vtrig_zone |

## 图像、视频与数据

| 功能 | 来源 | 本仓库改动与证据 | 独立实现 | 菜单标识 |
|---|---|---|---|---|
| RAW 总开关 | R3 v3.6.2 PR #37 | 适配本机 FL4，卸载时成组恢复。[验证明细](UPSTREAM-V362-PORT.md) | — | sub_rawov_root rawov_all |
| PGA 数字增益 | R3 v3.6.2 | 重定位本机表，已比对 RAW 像素。见 `68c57a4` | — | rawov_pga |
| Lim28 空间钳位 | R3 v3.6.2 | 匹配 A 版处理位置，待实拍对照。见 `68c57a4` | — | rawov_lim28 |
| SHD 镜头阴影 | R3 v3.6.2 | 适配本机校正表，待实拍对照。见 `68c57a4` | — | rawov_shd |
| LGA 半幅增益 | R3 v3.6.2 | 适配本机增益处理位置，待实拍对照。见 `68c57a4` | — | rawov_lga |
| MXCM 串扰校正 | R3 v3.6.2 | 修正本机描述符地址，待实拍对照。见 `8c9affb` | — | rawov_mxcm |
| USB PTP RAW 直出 | R3 v3.4 | 允许 PTP 库加载前预启用，切换 PC Remote 后激活。[记录](PTP-RAW-R3A.md) | — | p4_ptp_raw |
| USB Remote Transfer | R3 v3.7.3 | 运行时查找三个符号并核对操作表，失败则跳过。[记录](UPSTREAM-V373-PORT.md) | — | — |
| 视频编码、GOP、降噪和录制显示 | R3 | 适配本机视频接口和 FL4 分组。[记录](VIDEO-R3A.md) | — | sub_vid_root vid_en vid_os vid_gop vid_tier vid_codec vid_nr vid_dcv vid_rec_frame vid_chroma |
| Gyroflow 陀螺仪日志 | R3 v3.6.1、v3.7.3 | 重定位环形缓冲区、录制参数与镜头字段，实录待验。[记录](UPSTREAM-V373-PORT.md) | — | p5_gyro_log |
| LUT 包、影调与实时浮窗 | 早期 A 版、R3 v3.3 | 沿用早期 A 版基础，接入新版调节、PP 叠加及本机浮窗路径。[指南](LUT-GUIDE.md) | — | sub_lut_root p3_lut_sel p4_lut_pack p3_lut_scan sub_lut_mode p4_lut_open p3_lut_str p3_lut_con p3_lut_sat p4_lut_hl p4_lut_sh p3_lut_fade p4_lut_key p4_lut_side p4_lut_s1 |
| 白平衡增强与阻尼 | R3 v3.4 | 适配 A 版白平衡、采样与 LPF 阻尼，保留本机浮窗恢复。[记录](PORT-V34-WIP.md) | — | sub_wb_root wb_open wb_key wb_take wb_mode wb_lock wb_damp wb_sample wb_box wb_ref wb_k wb_tint wb_wp wb_zw wb_zm wb_zc wb_clm wb_sr wb_sb wb_save wb_load |

## 显示、操作与联网

| 功能 | 来源 | 本仓库改动与证据 | 独立实现 | 菜单标识 |
|---|---|---|---|---|
| 第七大类与显示分组 | R3 | 接入 A 版原生菜单和触摸路径。V2.25 保留四页。[记录](PORT-V33.md) | — | page1 page2 page3 page4 grp_disp_root |
| 水平仪与直方图同显 | R3，V1 载荷适配历史待考 | A 版使用本机生成的 V1 载荷，未引入 V2 载荷。[说明](../README.md) | — | p1_dual |
| 画幅遮罩与样式 | R3 | 逐槽核对 A 版网格偏移。[分析](MASK-ANALYSIS.md) | — | p2_mask p2_mstyle |
| UI 60fps | 早期机型实现，首创待考 | 沿用既有 UI 路径。[记录](PERF-60FPS.md) | — | p3_perf |
| 后屏取景 60fps | R3 | 适配本机取景路径，独立于 UI 加速。[记录](PORT-V200.md) | — | p4_rlcd60 |
| 实时取景波形 | R3、早期 A 版浮窗 | 改用兼容的显示路径，保留底图恢复和快捷菜单避让。[记录](UPSTREAM-V361-PORT.md) | — | p4_lvwave |
| 回放对焦、直接缩放 | R3 | 适配 A 版缩放和删除弹窗避让，未启用缺失的 VU3/5 路径。[记录](UPSTREAM-V361-PORT.md) | — | sub_pbe_root p1_pb |
| 回放示波器 | R3 | 接入本机回放状态和五档显示。[记录](PORT-V33.md) | — | p4_pbwave |
| 后屏校色、色调与预设 | R3，V2.25 引入 v3.7.3 模板 | 重定位 36 对模板，隔离取景器。见 [修复记录](UPSTREAM-V373-PORT.md) | `2b111ef` 实现部分模板可用时的筛选、延迟重试、仅恢复校色配置及模拟测试 | sub_dcal_root dcal_live dcal_key dcal_side dcal_s1 p3_dcal dcal_temp dcal_tint dcal_sat dcal_hue dcal_rgain dcal_ggain dcal_bgain dcal_save dcal_reset dcal_open_tone dcal_open_basic |
| 自定义快门声 | R3 | 接入 ADF 播放，禁用未定位的原厂音挂起。[说明](../README.md) | — | sub_sfx_root p1_sfx p2_sel p1_vol p2_prv p2_scan |
| 菜单触摸、Fn 和手势 | R3 | 接入 A 版触摸、滑页和返回操作。[记录](PORT-V33.md) | — | p1_tch |
| 曝光补偿波轮与长按调节 | R3 | 保留长按独立开关，未合入目标重映射实验。[记录](UPSTREAM-V361-PORT.md) | — | sub_ev_root p1_ev ev_hold_item |
| 圆盘快捷菜单 | R3 v3.3 | 适配多选择器中央长按、释放选择和退出残影处理。[记录](PORT-V33.md) | — | sub_rad_root p4_radial_key rad_trig rad_cfg |
| 5GHz Wi-Fi | 早期 A 版 | 保留本机六档实现，未移植 SDIO 聚合。[源码](../local/modules/a7r3_wifi5g.c) | — | p4_wifi5g |
| FTP 后台上传与状态 | R3 v3.6.1 | 复用文件系统映射，状态浮窗接入底图恢复。[记录](UPSTREAM-V361-PORT.md) | — | p4_ftp_menu p4_ftp_sync p4_ftp_mode p4_ftp_scan p4_ftp_clear ftp_row_wifi ftp_row_ftp ftp_row_ip |
| 中英文切换 | R3 v3.6.1 | 本机构建检查词表和生成头文件。[记录](UPSTREAM-V361-PORT.md) | — | p4_ui_lang |
| 自动保存、手动保存、重置 | R3 | 接入本机特性配置与启动恢复，校色单独重试。[源码](../vendor/upstream-src/modules/a7r3_config.c) | 校色恢复见上 | grp_cfg_root p4_cfg_auto p4_cfg_save p2_rst |
| 版本、作者与加载器信息 | R3 | 使用本仓库版本、目标机型和构建参数。[版本头](../vendor/upstream-src/core/a7r3_version.h) | — | p3_ver ver_row_ver ver_row_date ver_row_auth ver_row_note ver_row_ldr |

## 工具与分发

| 功能 | 来源 | 本仓库改动与证据 | 独立实现 |
|---|---|---|---|
| Windows 工具 | 早期 A 版 | 沿用驱动管理和 RAM 注入流程，配套本机载荷。[声明](../NOTICE.md) | — |
| Android 注入器 | 早期 A 版手机流程参考 | 维护本仓库包、版本及更新清单。[说明](MOBILE-INJECT.md) | 未逐文件核清，暂不归为整套原创 |
| 可选固化、A/B 启动 | [早期 A 版固化分支流程参考](PERSIST-OPTIONAL.md) | 单独维护 ABI 2 包和离线测试，与默认 RAM 包分离 | 具体部件按包内声明，未核清部分待考 |
| 来源覆盖检查 | 本仓库 | [脚本](../tools/check_feature_origins.py) 比对本分支菜单标识与本表 | 本仓库编写的检查逻辑 |

## 以后每次改功能

1. 先查原始文件和 Git 历史。来源写仓库、标签或提交、PR 和对应文件。参考设计、复用代码、沿用素材分别说明。保留许可及作者，新增外部素材同步维护 NOTICE。
2. 同一改动更新本表。写清外部实现做什么、A 版改了什么、独立写了哪部分。相同来源与改法的选项可共行，出现不同来源或本地行为时拆行。没有菜单的工具和后台功能也要记录。
3. 每个功能在提交正文、PR 和发布说明中保留“来源 / 本机改动 / 独立实现 / 验证”四项。独立开发列出需求、代码路径与测试。证据不足标待考。区分编译、离线模拟、启动、实际功能验收，写明未验证场景。
4. 在仓库根目录执行 `python tools/check_feature_origins.py`。它检查原生菜单节点是否有记录，忽略枚举值及重复选项。来源真实性、后台功能、动态行和素材由评审者核对。发布时把开发项移入稳定表，历史细节保留在对应版本记录中。
