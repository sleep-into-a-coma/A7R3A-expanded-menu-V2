# Licenses, primary upstream, historical references, and component inventory

A7R3A 拓展菜单 V2.25 is an independent, unofficial open-source project for
ILCE-7RM3A (fw 1.00 / build `37161_01.2021032401`). It is not affiliated with or
endorsed by Sony, Kevin2651486613, or 1219864497a-tech.

Current source repository:
<https://github.com/sleep-into-a-coma/A7R3A-expanded-menu-V2>

## Primary upstream and historical reference

| Role | Project | Ref | License |
|---|---|---|---|
| Core menu / feature upstream | [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu) | `v3.7.3`, commit `64c4ecb66e65d3f8e01a5141470b4c7f6e703256` | GPL-3.0 |
| Early A7R3A port and mobile injection reference | [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu) | tag `V1.80`, commit `f026721553eaf3b7159a0389c43afd885fa220d2` (2026-12-12) | GPL-3.0 |

- The core upstream v3.7.3 tree is the basis of `vendor/upstream-src/` (with A7R3A
  fixes) and of the menu, touch, playback/live-view scope, focus, display
  calibration, video, configuration, WB_EXT and PTP RAW modules.
- The A7R3A V1.80 project served as an early port and mobile injection workflow reference. Its reused code supplied the ILCE-7RM3A offset tables, RAM-injection
  chain, driver automation, and the original R3A LUT/WiFi/BULB14/STAPLE/LUT-view
  work extended by V2.00 through V2.25.
- See [NOTICE.md](NOTICE.md) for the full attribution and third-party
  notices.

## Overall license of this distribution

**GNU General Public License v3.0** (`GPL-3.0-only`). The complete license text
is the root [LICENSE](LICENSE) file. The combined work includes code derived from
the GPL-3.0 upstream projects above, so the distributed binaries and the combined
source tree are released under GPL-3.0. The corresponding source is included in
this repository and in the source release.

The original A7R3A V1.80 port files and injection tooling were historically
offered under the MIT License; those original permissions remain available under
[licenses/MIT-A7R3A.txt](licenses/MIT-A7R3A.txt). This does not remove or replace
  the GPL-3.0 obligations on the combined V2.00 through V2.25 work. Third-party components remain
under their own licenses listed below.

## Component inventory

| Component | License / origin |
|---|---|
| `dist/addon_lut.so`, `build.ps1` output, `local/`, `tools/*latest*.py`, and `vendor/upstream-src/` | GPL-3.0 as a combined work. `vendor/upstream-src/` is a modified copy of the Kevin2651486613 v3.7.3 tree; upstream copyrights remain with their authors. |
| `dist/a7r3_fl4_r3a.ko`, `prebuilt/a7r3_fl4_r3a.ko`, `kmod/fl4/` | GPL-3.0 in this distribution; the module metadata declares `license=GPL`. Portions originating from the A7R3A FL4 port carry MIT notices and remain available under MIT. |
| `dist/A7R3_PTP_Raw_GUI.exe`, `dist/pc_ptp_raw.py`, `dist/arw_dng.py` | Upstream v3.4 USB RAW host tools (official PyInstaller GUI asset and CLI scripts), GPL-3.0. Upstream source is available in the Kevin2651486613 repository named above. |
| `host/` injection tools, Windows driver helpers, `tools/` helper scripts | Original A7R3A tooling is MIT unless a file says otherwise. `host/gen_dual_hud_payload.py` is a GPL-3.0 clean-room generator for a runtime payload generated from the user's camera. |
| `dist/a7r3_dma.ko`, `prebuilt/a7r3_dma.ko` | Upstream v3.4 A7R3A-adapted, binary-patched DMA module; same GPL-3.0 terms as the corresponding upstream module. The upstream project ships this module as a precompiled binary; the five A7R3A constant patches are documented in `docs/PTP-RAW-R3A.md`. |
| `prebuilt/` historical modules and add-on builds | Same licenses as their corresponding source; retained for history. The official V2.25 artifacts are listed in `dist/SHA256SUMS.txt`. |
| `lut/*.bin` (6 packs, 60 looks) | GPL-3.0, byte-identical copies from [YN-error/a7r3-toolkit](https://github.com/YN-error/a7r3-toolkit) `prebuilt/lut/`, which took them from [dino2048/ZV-E10-Custom-LUT](https://github.com/dino2048/ZV-E10-Custom-LUT). See `lut/NOTICE.md`, `docs/LUT-PACKS.md`. |
| `vendor/upstream-src/modules/a7r3_lut_view_font.h`, `a7r3_display_cal_font.h`, `a7r3_radial_menu_font.h`, `a7r3_focus_bracket_font.h` | Glyph bitmaps generated from Source Han Sans SC under SIL OFL-1.1 by the scripts in `tools/`; copyright 2014-2025 Adobe and Source Han Sans contributors. Full license: [licenses/SourceHanSans-OFL.txt](licenses/SourceHanSans-OFL.txt). |
| `tools/gen_radial_menu_font.py`, `tools/gen_fb_view_font.py` | Adapted from the GPL-3.0 upstream v3.4 generator scripts (introduced in v3.3); generated glyph data is subject to the SIL OFL-1.1 terms above. |
| Optional persistence bundle `A7R3A-Persist-V2.25-Optional.zip` (separate V2.25 Release attachment, not in the default source zip) | GPL-3.0. Includes an ABI-2 variant of upstream v3.4's persistent auto-loader, upstream-derived PC installation/setup scripts, the V2.25 addon/FL4/DMA, and the `persist_sd_layout.py` helper. The five-byte loader variant is reproducible with `tools/build_v2_loader_variant.py`; upstream loader sources are available from [Kevin2651486613/a7r3-ram-extension-menu](https://github.com/Kevin2651486613/a7r3-ram-extension-menu) and the `feat-r3a固化` branch of [1219864497a-tech/A7R3A-expanded-menu](https://github.com/1219864497a-tech/A7R3A-expanded-menu). This optional bundle writes camera internal flash and is not installed by default. The earlier V2.21 optional bundle remains a historical Release attachment. |
| `.toolchain/` | Bundled third-party Python dependencies; each retains its own license in the corresponding `*.dist-info/licenses/` directory (pyusb, pycryptodome, cffi, cryptography, keystone-engine, libusb-package, Pillow, etc.). |
| `host/vendor/pmca/`, `host/win_driver/` | Third-party components under their own licenses, included in those directories (including MIT and LGPL-3.0 texts). |

## Firmware, camera data, and runtime payloads

No Sony firmware image, `av-cam.bin`, `libmpr.so`, camera-firmware glibc library,
or firmware extraction is distributed in this repository or its release packages.
`sysroot/README.md` explains how to create an optional local link environment from
the user's own camera dump.

The dual-level/histogram runtime payload is **not distributed**. The injector's
GPL-3.0 clean-room generator reads the user's `viewStlrec.uxc` read-only on the
user's own camera (or from a user-supplied local copy) and writes a temporary
`/tmp_bt/dual_hud_payload.bin`. If no valid payload can be produced, that menu item
stays greyed out.

All patches are RAM-only; nothing is written to flash. Removing power restores the
camera.

The default RAM-only package and Android APK do not import, compile, package,
or run a Flash installer. A **separate, high-risk optional PC persistence
bundle** is distributed only as an explicit Release attachment. Running it
writes `/etc/A7R3PRE.SO` and `/etc/ld.so.preload` on the camera's `nflasha10`;
invalidating the WBI snapshot requires a separate, explicitly authorized use
of the official `image_drop` interface. Modifying internal flash or the boot
chain can make the camera unbootable/bricked, requiring service-mode recovery
or repair. The 2026-12-28 real-device cold-boot success used the earlier
`d89bde13…` plugin; the historical V2.21 optional package (addon `97c1bb31…` +
FL4 `6b6c7564…`) completed a real cold boot on 2026-12-29. The final clean
V2.22fix addon `5675fd9c…`, the unchanged FL4 and ABI-2 loader completed a real
cold boot on 2026-12-30 (A slot, `seq=9`). The rebuilt V2.25 optional ZIP's
installer flow was not rerun end-to-end on the camera. Backups are attempted
before writes but do not guarantee recovery from every failure. See
[docs/PERSIST-OPTIONAL.md](docs/PERSIST-OPTIONAL.md) and the optional package's
own `README.md` and `docs/ONE-CLICK-PERSIST.md`.

## Trademarks

Sony, ILCE, and BIONZ are trademarks of Sony Group Corporation. This independent
project is not affiliated with or endorsed by Sony.
