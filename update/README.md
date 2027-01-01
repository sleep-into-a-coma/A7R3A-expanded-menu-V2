# Android 注入包更新协议

Android App **A7R3A Injector 2.0.0+** 可从本仓库的 `update/manifest.json`
读取菜单注入包。普通菜单/内核更新不再需要重新构建 APK。

当前（V2.24）manifest 为 `20270101-v224-48acfc31`：addon
`48acfc31…`（3,006,684 B）、FL4 `124ede28…`（56,724 B）、DMA `263e6b77…`
（10,512 B）；`menu_version` 为 `V2.24`，`payload_commit` 为产出该载荷的源提交
`d41333e…`。手机 2.0.3 内置同一载荷；2.0.0 及以上可在设置中检查更新取得。

## 固定读取顺序

1. `https://raw.githubusercontent.com/sleep-into-a-coma/A7R3A-expanded-menu-V2/main/update/manifest.json`
2. `https://cdn.jsdelivr.net/gh/sleep-into-a-coma/A7R3A-expanded-menu-V2@main/update/manifest.json`

载荷文件的路径由 manifest 固定列出，App 另外用路径白名单校验：

| key | 仓库路径 | 目标 |
|---|---|---|
| `addon` | `dist/addon_lut.so` | 菜单 addon |
| `kernel` | `dist/a7r3_fl4_r3a.ko` | WB FL4 |
| `dma` | `prebuilt/a7r3_dma.ko` | A7R3A DMA |

**加载器 `a7r3_ramload` 不在此 manifest 内**，始终由 APK 自己内置并校验，
因此 Git 更新不能替换可执行的 loader 或双显生成器。

## 生成与发布

只要 payload 本身已更新并推送，维护者只需刷新 manifest：

```powershell
$payload = git rev-parse HEAD
$id = "$(Get-Date -Format yyyyMMdd)-$($payload.Substring(0, 12))"
python tools\update_manifest.py --update-id $id --commit $payload
python tools\update_manifest.py --check --update-id $id --commit $payload
git add update/manifest.json
git commit -m "update: publish menu payload $id"
git push origin main
```

- `update_id` 为 `[A-Za-z0-9._-]{3,80}`，用于 App 私有载荷目录。
- `payload_commit` 记录产出该 payload 的源提交（默认当前 HEAD）。
- `menu_version` 使用菜单发布版本号，默认 `V2.24`。发布其他版本时显式传入 `--menu-version`。
- `min_app_version_code` 必须不大于兼容的 Android App versionCode；2.0.0 为 16。
- 每次更新必须使用新的 `update_id`；manifest 会固定三个文件的大小与 SHA-256。
- jsDelivr 可能滞后于 GitHub raw，且本仓库目前超过 jsDelivr 的 50 MB 限制而返回 403；
  App 仍先试 GitHub raw，因此当前可用主源是 GitHub raw。

## App 侧校验与边界

- HTTPS 固定为上述 Git 源，不接受 manifest 给出的任意下载地址。
- manifest schema、字段、路径白名单、大小上限、SHA-256 全部校验。
- 三个文件下载到 App 私有暂存目录并再次校验，随后检查 ARM ELF 类型，才原子切换。
- 更新失败不会覆盖当前有效载荷；设置页可恢复 APK 内置载荷。
- 这保证了传输与载荷完整性，但**没有独立于仓库的发布签名公钥**；信任根仍是该 GitHub 仓库。
  GitHub 账号/仓库被攻破且 `main` 被改写时，App 无法靠离线公钥区分。
- 更新只影响以后发起的注入；已注入的相机 RAM 不会由 App 改写。

历史 manifest 说明：

- `20261229-5015277`：App 2.0.0 首次发布时与内置载荷相同的基线。
- `20261229-aspect43-426be539`：首个菜单修复更新（issue #1 / 上游 `e6e04c8`）。
  它把 addon 从 `1c1eeb23…` 更新为 `426be539…`（2,275,400 B），修正原生 4:3 +
   JPEG 单独拍摄误报“存储卡空间不足”的缓存问题；FL4/DMA 未变。App 2.0.0 无需重装，
  在设置中检查更新即可。App 2.0.1 曾内置同一 addon。
- `20261229-v221-97c1bb31`：V2.21 载荷更新。addon 增加 aspect43 启动守卫
  （`97c1bb31…`），FL4 增加 WB LPF 阻尼与 ABI/STAT 健康探针竞态修复（`6b6c7564…`），
  DMA 不变。该组合已通过 2026-12-29 真冷启动（`STATE=OK slot=B seq=3`、`ARMED_RC=0`、
  `SDK_ASPECT43_NOOP=0`、`SDK_INSTALL_COMPLETE`、无 `SDK_FAULT`）。App 2.0.2 已内置
  同一组合；更早的 App 通过 Git 更新即可取得，无需重装 APK。
- `20261230-v222-5675fd9c`：V2.22fix 完整发布前仅同步主仓库/相机 SD 的中间节点。addon
  恢复 LIRO“插灯曝光模拟”并采用
  菜单退出/实时取景稳定后才发送恢复命令的安全路径，另含 STAPLE `-EBUSY` 容忍、aspect43
  启动延迟重建，并清除 C1 研究探针与已废弃的 Shot Result Preview 路线；FL4/DMA 未变。
  已由下面的 `20261230-v222fix-5675fd9c` 接替，不应再作为当前清单。
- `20261230-v222fix-5675fd9c`：V2.22fix 完整发布清单。载荷与上一项相同（clean addon
  `5675fd9c…`、FL4 `6b6c7564…`、DMA `263e6b77…`），`menu_version` 更新为 `V2.22fix`；
  手机 APK 重建为 2.0.2fix 并内置相同载荷。Android 2.0.0 及以上仍可由 Git 更新取得。
- `20270101-v224-48acfc31` 对应 V2.24（上游 v3.6.2）和 Android 2.0.3，更新插件及 FL4，DMA 不变。
