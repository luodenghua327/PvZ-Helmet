#requires -Version 5.1
<#
    pvz-mod-build.ps1 - build PvZ-Portable (Windows x64, static dependencies)

    Usage:
        powershell -NoProfile -File tools\pvz-mod-build.ps1
        powershell -NoProfile -File tools\pvz-mod-build.ps1 -Dist

    Prerequisites:
        * Visual Studio 2022 with the C++ desktop workload
        * CMake + Ninja (the VS-bundled copies are found automatically)
        * vcpkg, with the VCPKG_ROOT environment variable pointing at it
          (https://github.com/microsoft/vcpkg)

    The first run configures build\windows\cmake and installs the dependencies
    declared in third_party\PvZ-Portable\vcpkg.json. Later runs are incremental.
#>

param(
    [switch]$Dist
)

$ErrorActionPreference = 'Stop'

$repo     = Split-Path -Parent $PSScriptRoot
$source   = Join-Path $repo 'third_party\PvZ-Portable'
$buildDir = Join-Path $repo 'build\windows\cmake'
$distDir  = Join-Path $repo 'build\windows\dist'

if (-not (Test-Path (Join-Path $source 'CMakeLists.txt'))) {
    throw "Source tree not found: $source"
}

# Locate Visual Studio (vcvars64.bat + CMake).
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    throw 'vswhere.exe not found. Install Visual Studio 2022 with the C++ desktop workload.'
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw 'No Visual Studio installation with the C++ toolchain was found.'
}
$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
$cmake  = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
foreach ($p in @($vcvars, $cmake)) {
    if (-not (Test-Path $p)) { throw "Missing build prerequisite: $p" }
}

# Locate vcpkg.
$vcpkg = $env:VCPKG_ROOT
if (-not $vcpkg) {
    $candidates = @(
        (Join-Path $repo 'tools\vcpkg'),
        'D:\vcpkg',
        'C:\vcpkg'
    )
    $vcpkg = $candidates | Where-Object { Test-Path (Join-Path $_ 'scripts\buildsystems\vcpkg.cmake') } | Select-Object -First 1
}
if (-not $vcpkg -or -not (Test-Path (Join-Path $vcpkg 'scripts\buildsystems\vcpkg.cmake'))) {
    throw 'vcpkg not found. Clone https://github.com/microsoft/vcpkg, run bootstrap-vcpkg.bat, and set VCPKG_ROOT.'
}

# Configure once, then build.
$toolchain = Join-Path $vcpkg 'scripts\buildsystems\vcpkg.cmake'
if (-not (Test-Path (Join-Path $buildDir 'build.ninja'))) {
    Write-Host "Configuring: $buildDir" -ForegroundColor Cyan
    $configure = 'call "{0}" >nul 2>&1 && "{1}" -S "{2}" -B "{3}" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="{4}" -DVCPKG_TARGET_TRIPLET=x64-windows-static' -f $vcvars, $cmake, $source, $buildDir, $toolchain
    & cmd.exe /c $configure
    if ($LASTEXITCODE -ne 0) { throw "Configure failed (exit $LASTEXITCODE)" }
}

Write-Host "Building: $buildDir" -ForegroundColor Cyan
$build = 'call "{0}" >nul 2>&1 && "{1}" --build "{2}"' -f $vcvars, $cmake, $buildDir
& cmd.exe /c $build
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)" }

$exe = Join-Path $buildDir 'pvz-portable.exe'
if (-not (Test-Path $exe)) { throw "Executable not produced: $exe" }
Write-Host ("Build OK: {0} ({1:N1} MB)" -f $exe, ((Get-Item $exe).Length / 1MB)) -ForegroundColor Green

if ($Dist) {
    New-Item -ItemType Directory -Force -Path $distDir | Out-Null
    Copy-Item $exe (Join-Path $distDir 'pvz-portable.exe') -Force
    Write-Host "Copied to: $distDir" -ForegroundColor Green
    if (-not (Test-Path (Join-Path $distDir 'main.pak'))) {
        Write-Warning 'main.pak is not in dist; copy your own legally obtained copy there before running.'
    }
}
