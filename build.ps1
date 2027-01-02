# build.ps1 - independently maintained A7R3A menu with selected R3 features
#
# Pipeline:  vendor (adapted sources) -> build/src (rebase + A7R3A patches
#            + local overrides) -> addon_lut.so -> doctor/undef checks.
#
#   .\build.ps1                 full build
#   .\build.ps1 -RebaseOnly     only regenerate build/src
#   .\build.ps1 -Out <path>     alternate output .so
#
# The final menu module is build\addon_lut.so (the name test.ps1 expects).
# Toolchain: clang/lld via Zig cc, >= 0.11 (tested with 0.17.1).
#   set ZIG_EXE, or put zig.exe in .toolchain\, or pip install ziglang and put
#   the package on PYTHONPATH.
# Link inputs: sysroot\libc-2.11.2.so / libdl / libpthread from your own camera
# dump (not distributed).  The addon's own code is freestanding and should end
# up with zero strong undefined symbols.

param(
    [switch]$RebaseOnly,
    [string]$Out = ""
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
Set-Location $root

$py = "C:\Espressif\tools\python\python.exe"
if (-not (Test-Path -LiteralPath $py -ErrorAction SilentlyContinue)) { $py = "python" }

$zig = ""
if ($env:ZIG_EXE) { $zig = $env:ZIG_EXE }
elseif (Test-Path (Join-Path $root ".toolchain\ziglang\zig.exe")) { $zig = Join-Path $root ".toolchain\ziglang\zig.exe" }
elseif (Test-Path (Join-Path $root ".toolchain\zig.exe")) { $zig = Join-Path $root ".toolchain\zig.exe" }
$useZigModule = $false
if (-not $zig) {
    & $py -c "import ziglang" 2>$null
    if ($LASTEXITCODE -eq 0) { $useZigModule = $true }
}
if (-not $zig -and -not $useZigModule) {
    throw "zig not found (set ZIG_EXE, put zig.exe in .toolchain\, or pip install ziglang)"
}
function Invoke-Zig([string[]]$zargs) {
    if ($useZigModule) {
        & $py -m ziglang cc @zargs
    } else {
        & $zig cc @zargs
    }
}

$src = Join-Path $root "build\src"
$sys = Join-Path $root "sysroot"
if (-not $Out) { $Out = Join-Path $root "build\addon_lut.so" }

# ---------------------------------------------------------------- 1. rebase
& $py (Join-Path $root "tools\check_feature_origins.py")
if ($LASTEXITCODE -ne 0) { throw "feature origin check failed" }
Write-Host "[1/6] rebase A7R3A sources -> build/src" -ForegroundColor Cyan
& $py (Join-Path $root "tools\rebase_latest.py")
if ($LASTEXITCODE -ne 0) { throw "rebase_latest.py failed" }
Write-Host "[1b/6] runtime i18n catalog check" -ForegroundColor Cyan
& $py (Join-Path $root "tools\gen_i18n.py") --catalog-dir (Join-Path $root "tools\i18n") `
    --out (Join-Path $root "vendor\upstream-src\core\a7r3_i18n_table.h") --check
if ($LASTEXITCODE -ne 0) { throw "runtime i18n catalog/header mismatch" }
Write-Host "[2/6] A7R3A source patches" -ForegroundColor Cyan
& $py (Join-Path $root "tools\port_patches_latest.py")
if ($LASTEXITCODE -ne 0) { throw "port_patches_latest.py failed" }

# Local overrides (old proven A7R3A modules, stubs for unsupported v3.3
# kernel features, and the runtime symbol resolver).
foreach ($pair in @(@("local\core", "core"), @("local\modules", "modules"))) {
    $from = Join-Path $root $pair[0]
    $to = Join-Path $src $pair[1]
    if (Test-Path $from) {
        $n = 0
        Get-ChildItem $from -File | ForEach-Object {
            Copy-Item $_.FullName (Join-Path $to $_.Name) -Force
            $n++
        }
        Write-Host ("    overrides: {0} file(s) from {1}" -f $n, $pair[0])
    }
}

# The runtime kernel module uses the R3A FD map (legacy BULB14 at 0x7E60,
# aspect-43 at 0x7E61, bank at 0x7E65).  The rebased upstream tree carries the
# newer R3 FD map by default, so make every user-space module compile against
# the same ABI as the .ko.
Copy-Item (Join-Path $root "kmod\fl4\fl4_abi.h") (Join-Path $src "kmod\a7r3_fl4_abi.h") -Force
Write-Host "    ABI: kmod/fl4/fl4_abi.h -> build/src/kmod/a7r3_fl4_abi.h"

if ($RebaseOnly) { return }

# ---------------------------------------------------------------- 2. compile
Write-Host "[3/6] compile" -ForegroundColor Cyan
$coreNames = @("a7r3_sys.c", "a7r3_fb.c", "a7r3_draw.c", "a7r3_draw_latin4.c", "a7r3_input.c", "a7r3_i18n.c", "a7r3_rt.c")
$moduleNames = @(
    "a7r3_dual_hud.c", "a7r3_pb_focus.c", "a7r3_pb_wave.c", "a7r3_lv_wave.c",
    "a7r3_audio_pos.c", "a7r3_disp_state.c", "a7r3_radial_menu.c",
    "a7r3_ai_bridge.c",
    "a7r3_shutter_sfx.c", "a7r3_menu_touch.c", "a7r3_gesture.c",
    "a7r3_lut.c", "a7r3_lut_view.c",
    "a7r3_bulb14.c", "a7r3_staple_track.c", "a7r3_wifi5g.c",
    "a7r3_focus_bracket.c", "a7r3_focus_bracket_view.c",
    "a7r3_display_cal.c", "a7r3_perf_fix.c",
    "a7r3_rear_lcd60.c", "a7r3_ev_dial.c", "a7r3_config.c",
    "a7r3_native_tab7.c",
    "a7r3_frame_mask.c", "a7r3_aspect43.c", "a7r3_video_mod.c", "a7r3_hevc_mux.c",
    "a7r3_long_exp.c", "a7r3_kmod.c",
    "a7r3_sw_jpeg.c", "a7r3_double_exp.c", "a7r3_wb_ext.c", "a7r3_ptp_raw.c", "a7r3_liro.c",
    "a7r3_gyro_log.c", "a7r3_laea5.c", "a7r3_pixel_bin.c", "a7r3_ftp_sync.c", "a7r3_vis_trig.c",
    "a7r3_raw_overrides.c", "a7r3_remote_transfer.c", "a7r3_af_limit.c", "a7r3_dof_hud.c",
    "a7r3_aed_switcher.c", "a7r3_aed_boost.c",
    "a7r3_feature_stubs.c"
)
$sources = @((Join-Path $root "local\a7r3a_entry.c"),
             (Join-Path $root "local\a7r3a_mem.c"))
foreach ($n in $coreNames) { $sources += (Join-Path $src ("core\" + $n)) }
foreach ($n in $moduleNames) { $sources += (Join-Path $src ("modules\" + $n)) }

foreach ($f in $sources) {
    if (-not (Test-Path -LiteralPath $f)) { throw "missing source: $f" }
}

$zargs = @(
    '-target', 'arm-linux-gnueabi', '-mcpu=cortex_a9', '-mfloat-abi=soft',
    '-shared', '-fPIC', '-O2', '-nostdlib', '-ffreestanding', '-fno-builtin',
    '-fno-exceptions', '-fno-unwind-tables', '-fno-asynchronous-unwind-tables',
    '-Wno-date-time', '-DA7R3A_BUILD=1',
    '-fvisibility=hidden',
    # LIRO ("插灯曝光模拟") is restored using the A7R3A converter table and
    # mapped libObj/viewUnified2 capabilities; WB_EXT and PTP_RAW use the
    # A7R3A FL4 WB port plus the reconstructed DMA ABI.
    '-DA7R3_FEAT_LIRO=1', '-DA7R3_FEAT_WB_EXT=1', '-DA7R3_FEAT_PTP_RAW=1',
    '-DA7R3_FEAT_RAW_OVERRIDES=1',
    # Remove debug info to fit ABI 2. Dynamic imports are checked below.
    '-Wl,-Bsymbolic', '-Wl,--strip-debug',
    '-include', (Join-Path $src "core\a7r3_rt.h"),
    '-I', $src, '-I', (Join-Path $src "core"), '-I', (Join-Path $src "modules"),
    '-I', (Join-Path $src "legacy"), '-I', (Join-Path $src "kmod"),
    '-I', (Join-Path $root "include"),
    '-o', $Out
) + $sources

# R3/A7R3A glibc are only symbol providers for the link; the freestanding
# module does not import libc.  Keep the argument list compatible with the old
# port so a local sysroot dump works.
$libs = @()
foreach ($n in "libc-2.11.2.so", "libdl-2.11.2.so", "libpthread-2.11.2.so") {
    $p = Join-Path $sys $n
    if (Test-Path -LiteralPath $p) { $libs += $p }
}
if ($libs.Count -eq 3) {
    $zargs = $zargs + $libs
    Write-Host "    link symbols from sysroot\ (local dump)"
} else {
    Write-Host "    sysroot glibc not present - freestanding link without libs"
}

Invoke-Zig $zargs
if ($LASTEXITCODE -ne 0) { throw "compile failed" }

# ------------------------------------------------------- 3. dt_relcount fix
Write-Host "[4/6] DT_RELCOUNT -> DT_DEBUG" -ForegroundColor Cyan
$env:PYTHONIOENCODING = 'utf-8'
& $py (Join-Path $root "tools\so_doctor.py") fix $Out | Select-Object -Last 1
if ($LASTEXITCODE -ne 0) { throw "so_doctor failed" }

# ------------------------------------------------------- 4. symbol sanity
Write-Host "[5/6] undefined-symbol check" -ForegroundColor Cyan
& $py (Join-Path $root "tools\undef_check.py") $Out
if ($LASTEXITCODE -ne 0) { throw "strong undefined symbols present" }
& $py (Join-Path $root "tools\check_aspect43_fix.py") $Out
if ($LASTEXITCODE -ne 0) { throw "aspect43 fix regression check failed" }
& $py (Join-Path $root "tools\check_liro_fix.py") $Out
if ($LASTEXITCODE -ne 0) { throw "LIRO build regression check failed" }
& $py (Join-Path $root "tools\check_v361_carry.py")
if ($LASTEXITCODE -ne 0) { throw "v3.7.4 / V2.26-dev carry check failed" }

if ((Get-Item -LiteralPath $Out).Length -gt 3MB) { throw "addon exceeds the 3 MiB persistence limit" }
Write-Host "[6/6] done" -ForegroundColor Cyan
Write-Host "[OK] $Out ($((Get-Item -LiteralPath $Out).Length) B)" -ForegroundColor Green
