# build_zig.ps1 - build the A7R3A FL4 kernel module with Zig cc (no ARM GCC required)
#
#   .\kmod\fl4\build_zig.ps1
#   .\kmod\fl4\build_zig.ps1 -Out ..\..\prebuilt\a7r3_fl4_r3a.ko
#
# The resulting object is a relocatable ET_REL module.  fix_flags.py stamps
# EF_ARM_ABI_FLOAT_SOFT (0x200) to match the modules proven on this camera.

param(
    [string]$Out = ""
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$project = (Resolve-Path (Join-Path $root "..\..")).Path
if (-not $Out) { $Out = Join-Path $root "build\a7r3_fl4_r3a.ko" }
elseif (-not [System.IO.Path]::IsPathRooted($Out)) { $Out = Join-Path $root $Out }
$Out = [System.IO.Path]::GetFullPath($Out)

$py = "C:\Espressif\tools\python\python.exe"
if (-not (Test-Path -LiteralPath $py -ErrorAction SilentlyContinue)) { $py = "python" }

$zig = ""
if ($env:ZIG_EXE) { $zig = $env:ZIG_EXE }
elseif (Test-Path (Join-Path $project ".toolchain\ziglang\zig.exe")) {
    $zig = Join-Path $project ".toolchain\ziglang\zig.exe"
}
elseif (Test-Path (Join-Path $project ".toolchain\zig.exe")) {
    $zig = Join-Path $project ".toolchain\zig.exe"
}
$useZigModule = $false
if (-not $zig) {
    & $py -c "import ziglang" 2>$null
    if ($LASTEXITCODE -eq 0) { $useZigModule = $true }
}
if (-not $zig -and -not $useZigModule) {
    throw "zig not found (set ZIG_EXE, put zig.exe in .toolchain\, or pip install ziglang)"
}

function Invoke-Zig([string[]]$zargs) {
    if ($useZigModule) { & $py -m ziglang cc @zargs }
    else { & $zig cc @zargs }
}

$build = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $build | Out-Null
New-Item -ItemType Directory -Force -Path (Split-Path $Out -Parent) | Out-Null

$cflags = @(
    "-target", "arm-freestanding-eabi", "-mcpu=cortex_a9", "-marm",
    "-mfloat-abi=soft", "-mno-unaligned-access", "-ffreestanding",
    "-fno-builtin", "-fno-pic", "-fno-pie", "-fno-stack-protector",
    "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    "-fno-delete-null-pointer-checks", "-g0", "-std=gnu11", "-Os",
    "-I", $root
)

$objects = @()
foreach ($unit in @(
    @("fl4.c", "fl4.o"),
    @("fl4_video_stubs.c", "fl4_video_stubs.o"),
    @("a7r3_wb_stub.c", "a7r3_wb_stub.o"),
    @("fl4_stubs.S", "fl4_stubs.o"),
    @("fl4_meta.S", "fl4_meta.o")
)) {
    $src = Join-Path $root $unit[0]
    $obj = Join-Path $build $unit[1]
    Invoke-Zig ($cflags + @("-c", $src, "-o", $obj))
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $($unit[0])" }
    $objects += $obj
}

Invoke-Zig (@("-target", "arm-freestanding-eabi", "-r", "-o", $Out) + $objects)
if ($LASTEXITCODE -ne 0) { throw "link failed" }

& $py (Join-Path $root "fix_flags.py") $Out
if ($LASTEXITCODE -ne 0) { throw "fix_flags.py failed" }

Write-Host "[OK] $Out ($((Get-Item -LiteralPath $Out).Length) B)" -ForegroundColor Green
