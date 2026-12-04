<#
.SYNOPSIS
    PvZ-Portable Windows (MSVC x64) 一键构建脚本。

.DESCRIPTION
    一条命令完成：工具链探测 -> Ninja/vcpkg 准备 -> 依赖安装 -> CMake 配置 -> 编译 -> 产物归集。
    脚本是幂等的：重复执行会复用已有的 vcpkg 依赖、CMake 缓存和 ninja 增量目标，不会重复下载/编译。

    依赖来源：vcpkg CLASSIC 模式（不使用 manifest 模式的 registry baseline，避免
    https://github.com/microsoft/vcpkg 的 git fetch 在弱网/被墙时反复失败）。
    triplet 固定为 x64-windows-static（README 明确 MSVC 用静态 triplet，项目 CMakeLists
    会据此把 MSVC 运行时切到静态 /MT）。

.PARAMETER RepoRoot
    包含 third_party\PvZ-Portable 的仓库根目录。默认取脚本所在目录的上一级。

.PARAMETER BuildDir
    构建目录，默认 <RepoRoot>\build\windows。

.PARAMETER Configuration
    CMake 构建类型，默认 Release。

.PARAMETER Triplet
    vcpkg triplet，默认 x64-windows-static。

.PARAMETER SkipDeps
    跳过 vcpkg 依赖安装（依赖已就绪时使用）。

.PARAMETER Clean
    先删除 CMake 构建目录（不删 vcpkg 依赖），做一次干净的重新配置+编译。

.PARAMETER SmokeTest
    编译完成后启动 exe 做一次冒烟测试：非阻塞启动，等待若干秒，记录窗口标题/退出码，然后结束进程。
    本机没有版权素材（main.pak / properties），预期结果是弹出 "FATAL ERROR" 对话框提示缺少素材。

.EXAMPLE
    pwsh -File scripts\build-windows.ps1

.EXAMPLE
    pwsh -File scripts\build-windows.ps1 -Clean -SmokeTest
#>
[CmdletBinding()]
param(
    [string]$RepoRoot,
    [string]$BuildDir,
    [ValidateSet('Release', 'Debug', 'RelWithDebInfo', 'MinSizeRel')]
    [string]$Configuration = 'Release',
    [string]$Triplet = 'x64-windows-static',
    [switch]$SkipDeps,
    [switch]$Clean,
    [switch]$SmokeTest,
    [int]$Jobs = 0
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

# ---------------------------------------------------------------------------
# 常量：本机已验证过的工具/依赖版本（仅用于日志与偏差提示，不强制）
# ---------------------------------------------------------------------------
$KnownGood = [ordered]@{
    cmake  = '4.2.1'
    ninja  = '1.13.2'
    msvc   = '19.51 (VCToolsVersion 14.51.36231)'
    vcpkg  = '2026-10-29-139f2e53438b1529e178f6295bc563f4e0de734f'
    deps   = 'sdl3 3.4.20 / sdl3-mixer 3.2.4 / libopenmpt 0.8.7#1 / libpng 1.6.59#1 / libjpeg-turbo 3.2.1 / zlib 1.4'
}
$NinjaVersion = '1.13.2'
$VcpkgDeps = @('sdl3', 'sdl3-mixer', 'libopenmpt', 'libpng', 'libjpeg-turbo', 'zlib')

$script:StepTimings = [System.Collections.Generic.List[object]]::new()

function Write-Step([string]$Message) {
    Write-Host ''
    Write-Host "==> $Message" -ForegroundColor Cyan
}

function Invoke-Timed([string]$Name, [scriptblock]$Action) {
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $result = & $Action
    $sw.Stop()
    $script:StepTimings.Add([pscustomobject]@{ Step = $Name; Seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1) })
    Write-Host ("    [{0}] 用时 {1:N1}s" -f $Name, $sw.Elapsed.TotalSeconds) -ForegroundColor DarkGray
    return $result
}

function Find-Executable {
    <# 在候选路径 + PATH 中查找可执行文件，返回绝对路径或 $null #>
    param([string[]]$Candidates, [string]$Name)
    foreach ($c in $Candidates) {
        if ($c -and (Test-Path -LiteralPath $c -PathType Leaf)) { return (Resolve-Path -LiteralPath $c).Path }
    }
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

function Invoke-Native {
    <# 执行原生程序；把 stderr 也当普通输出，按退出码决定是否抛错 #>
    param(
        [Parameter(Mandatory)][string]$FilePath,
        [string[]]$ArgumentList = @(),
        [string]$WorkingDirectory,
        [string]$LogPath,
        [switch]$AllowFailure
    )
    $prevCwd = [Environment]::CurrentDirectory
    # PS 5.1: 原生程序写到 stderr 的内容会被包装成 ErrorRecord；在 $ErrorActionPreference='Stop'
    # 下会直接终止脚本。这里临时降级为 Continue，由退出码决定成败。
    $prevEap = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    if ($WorkingDirectory) { [Environment]::CurrentDirectory = $WorkingDirectory }
    try {
        if ($LogPath) {
            $out = & $FilePath @ArgumentList 2>&1 | ForEach-Object { "$_" }
            $out | Set-Content -LiteralPath $LogPath -Encoding utf8
            $code = $LASTEXITCODE
        }
        else {
            & $FilePath @ArgumentList 2>&1 | ForEach-Object { Write-Host "    $_" }
            $code = $LASTEXITCODE
        }
    }
    finally {
        [Environment]::CurrentDirectory = $prevCwd
        $ErrorActionPreference = $prevEap
    }
    if ($code -ne 0 -and -not $AllowFailure) {
        if ($LogPath) { Get-Content -LiteralPath $LogPath -Tail 40 | ForEach-Object { Write-Host "    $_" -ForegroundColor DarkYellow } }
        throw "命令失败 (exit=$code): $FilePath $($ArgumentList -join ' ')"
    }
    return $code
}

# ---------------------------------------------------------------------------
# 0. 定位仓库
# ---------------------------------------------------------------------------
if (-not $RepoRoot) { $RepoRoot = Split-Path -Parent $PSScriptRoot }
$RepoRoot = (Resolve-Path -LiteralPath $RepoRoot).Path
$SrcDir = Join-Path $RepoRoot 'third_party\PvZ-Portable'
$ToolsDir = Join-Path $RepoRoot 'tools'
if (-not $BuildDir) { $BuildDir = Join-Path $RepoRoot 'build\windows' }

Write-Host '==============================================================' -ForegroundColor Green
Write-Host ' PvZ-Portable Windows build (MSVC x64 / static triplet)' -ForegroundColor Green
Write-Host '==============================================================' -ForegroundColor Green
Write-Host "  repo        : $RepoRoot"
Write-Host "  source      : $SrcDir"
Write-Host "  build dir   : $BuildDir"
Write-Host "  config      : $Configuration"
Write-Host "  triplet     : $Triplet"
Write-Host "  pwsh        : $($PSVersionTable.PSVersion) ($([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture))"

if (-not (Test-Path -LiteralPath (Join-Path $SrcDir 'CMakeLists.txt'))) {
    throw "找不到源码：$SrcDir\CMakeLists.txt 不存在。请先克隆 PvZ-Portable 到 third_party\PvZ-Portable。"
}

$LogDir = Join-Path $BuildDir 'logs'
New-Item -ItemType Directory -Force -Path $LogDir | Out-Null
$Stamp = Get-Date -Format 'yyyyMMdd-HHmmss'

# ---------------------------------------------------------------------------
# 1. 定位工具链：CMake / MSVC / Ninja / vcpkg
# ---------------------------------------------------------------------------
Write-Step '1/6 探测工具链'

$cmake = Find-Executable -Name 'cmake' -Candidates @(
    (Join-Path $ToolsDir 'cmake\bin\cmake.exe'),
    'D:\CMacke\bin\cmake.exe',
    'C:\Program Files\CMake\bin\cmake.exe'
)
if (-not $cmake) { throw ' 找不到 cmake。请安装 CMake 或把 cmake.exe 放进 tools\cmake\bin\。' }
$cmakeVersion = (& $cmake --version | Select-Object -First 1) -replace '^cmake version\s+', ''
Write-Host "    cmake  : $cmake ($cmakeVersion)"

$vcvars = Find-Executable -Name 'vcvars64.bat' -Candidates @(
    (Join-Path $ToolsDir 'vs\vcvars64.bat'),
    'D:\vs\VC\Auxiliary\Build\vcvars64.bat',
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat",
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
)
if (-not $vcvars) {
    # 用 vswhere 兜底
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
        if ($vsPath) {
            $cand = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
            if (Test-Path -LiteralPath $cand) { $vcvars = $cand }
        }
    }
}
if (-not $vcvars) { throw ' 找不到 Visual Studio x64 开发者环境 (vcvars64.bat)。请安装 "使用 C++ 的桌面开发" 工作负载。' }
Write-Host "    vcvars : $vcvars"

# Ninja：优先 tools\ninja\ninja.exe，其次 PATH；都没有就下载官方发行包（仅首次）
$ninja = Find-Executable -Name 'ninja' -Candidates @((Join-Path $ToolsDir 'ninja\ninja.exe'))
if (-not $ninja) {
    Write-Host "    ninja  : 未找到，下载官方 v$NinjaVersion ..." -ForegroundColor Yellow
    New-Item -ItemType Directory -Force -Path (Join-Path $ToolsDir 'ninja') | Out-Null
    $zip = Join-Path $ToolsDir "ninja-$NinjaVersion.zip"
    $url = "https://github.com/ninja-build/ninja/releases/download/v$NinjaVersion/ninja-win.zip"
    Invoke-WebRequest -Uri $url -OutFile $zip -UseBasicParsing
    Expand-Archive -LiteralPath $zip -DestinationPath (Join-Path $ToolsDir 'ninja') -Force
    $ninja = Join-Path $ToolsDir 'ninja\ninja.exe'
}
if (-not (Test-Path -LiteralPath $ninja)) { throw " ninja 不可用：$ninja" }
$ninjaVersion = (& $ninja --version)
Write-Host "    ninja  : $ninja ($ninjaVersion)"

$vcpkgRoot = Join-Path $ToolsDir 'vcpkg'
# 本机全局 VCPKG_ROOT 指向 D:\vs\VC\vcpkg（VS 自带），与本地 clone 不一致会触发 warning；
# 显式覆盖成我们自己的根目录。
$env:VCPKG_ROOT = $vcpkgRoot
$vcpkgExe = Join-Path $vcpkgRoot 'vcpkg.exe'
if (-not (Test-Path -LiteralPath $vcpkgExe)) {
    Write-Host '    vcpkg  : 未找到，克隆并 bootstrap ...' -ForegroundColor Yellow
    New-Item -ItemType Directory -Force -Path $ToolsDir | Out-Null
    if (-not (Test-Path -LiteralPath (Join-Path $vcpkgRoot 'bootstrap-vcpkg.bat'))) {
        Invoke-Native -FilePath 'git' -ArgumentList @('clone', '--depth', '1', 'https://github.com/microsoft/vcpkg.git', $vcpkgRoot)
    }
    Invoke-Native -FilePath 'cmd' -ArgumentList @('/c', "`"$(Join-Path $vcpkgRoot 'bootstrap-vcpkg.bat')`" -disableMetrics") -WorkingDirectory $vcpkgRoot
}
if (-not (Test-Path -LiteralPath $vcpkgExe)) { throw " vcpkg bootstrap 失败：$vcpkgExe 不存在" }
$vcpkgVersionLine = (& $vcpkgExe version | Select-String 'version').Line
Write-Host "    vcpkg  : $vcpkgRoot ($vcpkgVersionLine)"

$toolchain = Join-Path $vcpkgRoot 'scripts\buildsystems\vcpkg.cmake'
if (-not (Test-Path -LiteralPath $toolchain)) { throw " 找不到 vcpkg 工具链文件：$toolchain" }

# ---------------------------------------------------------------------------
# 2. 进入 MSVC 开发者环境（vcvars64 的环境变量注入当前进程）
# ---------------------------------------------------------------------------
Write-Step '2/6 加载 MSVC 开发者环境'
Invoke-Timed 'vcvars64' {
    $lines = & cmd /c "call `"$vcvars`" >nul 2>&1 && set"
    $count = 0
    foreach ($line in $lines) {
        if ($line -match '^([^=]+)=(.*)$') {
            try { Set-Item -Path ("env:" + $matches[1]) -Value $matches[2] -ErrorAction Stop; $count++ } catch { }
        }
    }
    if ($count -lt 20) { throw "vcvars64.bat 环境注入失败（只解析到 $count 个变量）" }
    $count
} | Out-Null
Write-Host "    cl.exe : $((& cmd /c 'cl 2>&1' | Select-Object -First 1) -replace '^.*?: ', '')"
Write-Host "    VCToolsVersion : $env:VCToolsVersion"

# ---------------------------------------------------------------------------
# 3. vcpkg 依赖（classic 模式，装到 tools\vcpkg\installed\<triplet>）
# ---------------------------------------------------------------------------
$installedDir = Join-Path $vcpkgRoot "installed\$Triplet"
$depStamp = Join-Path $BuildDir ".deps-$Triplet.stamp"
$depsReady = $true
foreach ($dep in @('sdl3', 'sdl3-mixer', 'libopenmpt', 'libpng', 'libjpeg-turbo', 'zlib')) {
    if (-not (Test-Path -LiteralPath (Join-Path $installedDir "share\$dep"))) { $depsReady = $false; break }
}
if (-not (Test-Path -LiteralPath (Join-Path $installedDir 'include\SDL3\SDL.h'))) { $depsReady = $false }

Write-Step "3/6 vcpkg 依赖 ($Triplet)"
if ($SkipDeps) {
    Write-Host '    已指定 -SkipDeps，跳过。'
}
elseif ($depsReady) {
    Write-Host "    依赖已就绪，跳过安装（$installedDir）" -ForegroundColor DarkGray
}
else {
    $env:VCPKG_DISABLE_METRICS = '1'
    # 本地二进制缓存：重复构建/换构建目录时免重编依赖
    $env:VCPKG_BINARY_SOURCES = "clear;files,$(Join-Path $RepoRoot 'build\vcpkg-bincache'),readwrite"
    $vcpkgLog = Join-Path $LogDir "vcpkg-install-$Stamp.log"
    Write-Host "    安装中（首次约 10-30 分钟，日志 $vcpkgLog）..." -ForegroundColor Yellow
    Invoke-Timed 'vcpkg install' {
        Invoke-Native -FilePath $vcpkgExe -WorkingDirectory $vcpkgRoot -LogPath $vcpkgLog -ArgumentList (@(
                'install', "--triplet=$Triplet",
                "--x-buildtrees-root=$(Join-Path $BuildDir 'vcpkg-buildtrees')",
                "--downloads-root=$(Join-Path $vcpkgRoot 'downloads')",
                '--clean-buildtrees-after-build'
            ) + $VcpkgDeps)
    } | Out-Null
}
foreach ($f in @(
        'include\SDL3\SDL.h',
        'include\SDL3_mixer\SDL_mixer.h',
        'share\sdl3\vcpkg.spdx.json',
        'lib\SDL3-static.lib',
        'lib\SDL3_mixer-static.lib',
        'lib\openmpt.lib',
        'lib\libpng16.lib'
    )) {
    $p = Join-Path $installedDir $f
    if (-not (Test-Path -LiteralPath $p)) { throw " 依赖不完整，缺少 $p" }
}
Set-Content -LiteralPath $depStamp -Value ("{0}`n$Triplet`n{1}" -f (Get-Date -Format o), ($VcpkgDeps -join ' ')) -Encoding utf8

# ---------------------------------------------------------------------------
# 4. CMake 配置
# ---------------------------------------------------------------------------
Write-Step "4/6 CMake 配置 ($($cmakeVersion))"
if ($Clean -and (Test-Path -LiteralPath $BuildDir)) {
    Write-Host "    -Clean：删除 $BuildDir" -ForegroundColor Yellow
    Remove-Item -LiteralPath $BuildDir -Recurse -Force
}
$cmakeDir = Join-Path $BuildDir 'cmake'
New-Item -ItemType Directory -Force -Path $cmakeDir | Out-Null

# 关键参数说明：
#  -DVCPKG_MANIFEST_MODE=OFF  经典模式，避免 vcpkg 去 git fetch github 上的 registry baseline
#  -DCMAKE_TOOLCHAIN_FILE     让 find_package 命中 vcpkg 静态库
#  -DVCPKG_TARGET_TRIPLET     -static 会让项目把 MSVC 运行库切成 /MT（见 CMakeLists.txt:30-36）
$configureLog = Join-Path $LogDir "cmake-configure-$Stamp.log"
Invoke-Timed 'cmake configure' {
    Invoke-Native -FilePath $cmake -WorkingDirectory $RepoRoot -LogPath $configureLog -ArgumentList @(
        '-S', $SrcDir,
        '-B', $cmakeDir,
        '-G', 'Ninja',
        "-DCMAKE_BUILD_TYPE=$Configuration",
        "-DCMAKE_MAKE_PROGRAM=$ninja",
        "-DCMAKE_TOOLCHAIN_FILE=$toolchain",
        "-DVCPKG_TARGET_TRIPLET=$Triplet",
        '-DVCPKG_MANIFEST_MODE=OFF',
        '-DCONSOLE=OFF',
        '-DCMAKE_COLOR_DIAGNOSTICS=ON'
    )
} | Out-Null
Write-Host "    日志: $configureLog"

# ---------------------------------------------------------------------------
# 5. 编译
# ---------------------------------------------------------------------------
Write-Step '5/6 编译'
$buildLog = Join-Path $LogDir "cmake-build-$Stamp.log"
if ($Jobs -le 0) { $Jobs = [Math]::Max(1, [Environment]::ProcessorCount) }
Write-Host "    ninja -j $Jobs（全量首次约 5-15 分钟）..."
Invoke-Timed 'cmake build' {
    Invoke-Native -FilePath $cmake -WorkingDirectory $RepoRoot -LogPath $buildLog -ArgumentList @(
        '--build', $cmakeDir, '--config', $Configuration, '--', "-j$Jobs"
    )
} | Out-Null
Write-Host "    日志: $buildLog"

$builtExe = Join-Path $cmakeDir 'pvz-portable.exe'
if (-not (Test-Path -LiteralPath $builtExe)) { throw " 编译结束但找不到产物：$builtExe" }

# ---------------------------------------------------------------------------
# 6. 归集产物
# ---------------------------------------------------------------------------
Write-Step '6/6 归集产物'
$distDir = Join-Path $BuildDir 'dist'
New-Item -ItemType Directory -Force -Path $distDir | Out-Null
$distExe = Join-Path $distDir 'pvz-portable.exe'
Copy-Item -LiteralPath $builtExe -Destination $distExe -Force

$exeInfo = Get-Item -LiteralPath $distExe
$versionInfo = $exeInfo.VersionInfo
$hash = (Get-FileHash -LiteralPath $distExe -Algorithm SHA256).Hash
Write-Host "    产物 : $distExe"
Write-Host ("    大小 : {0:N0} 字节 ({1:N1} MB)" -f $exeInfo.Length, ($exeInfo.Length / 1MB))
Write-Host "    SHA256 : $hash"
if ($versionInfo.FileVersion) { Write-Host "    FileVersion : $($versionInfo.FileVersion)" }

# 同目录留一份 README，说明素材放哪
$runtimeReadme = Join-Path $distDir 'README-RUNTIME.txt'
@"
PvZ-Portable Windows x64 (Release, 静态链接)

启动方式：双击 pvz-portable.exe
素材要求：本目录需要放 main.pak 和 properties/ 目录（来自你合法购买的正版
          Plants vs. Zombies GOTY 版），否则程序会弹窗提示缺少素材并退出。
          也可用 -resdir <path> 指定素材目录。

存档位置：%APPDATA%\io.github.wszqkzqk\PvZPortable\
          （userdata\ 存档、cache64\ 缓存、registry.regemu 设置）

构建信息：
  source commit : $(git -C $SrcDir rev-parse --short HEAD 2>$null)
  cmake         : $cmakeVersion
  msvc          : $env:VCToolsVersion
  triplet       : $Triplet
  built at      : $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')
  sha256        : $hash
"@ | Set-Content -LiteralPath $runtimeReadme -Encoding utf8
Write-Host "    说明 : $runtimeReadme"

# ---------------------------------------------------------------------------
# 汇总
# ---------------------------------------------------------------------------
Write-Host ''
Write-Host '==============================================================' -ForegroundColor Green
Write-Host ' 构建成功' -ForegroundColor Green
Write-Host '==============================================================' -ForegroundColor Green
$script:StepTimings | Format-Table -AutoSize | Out-String | Write-Host
Write-Host (" 合计 {0:N1}s" -f (($script:StepTimings | Measure-Object Seconds -Sum).Sum))
Write-Host ''
Write-Host " 产物: $distExe"
Write-Host " 大小: $([math]::Round($exeInfo.Length / 1MB, 1)) MB"
Write-Host ''

# ---------------------------------------------------------------------------
# 可选：冒烟测试（非阻塞启动 -> 等待 -> 记录窗口标题/退出码 -> 结束）
# ---------------------------------------------------------------------------
if ($SmokeTest) {
    Write-Step '冒烟测试：启动 exe 并观察'
    $smokeLog = Join-Path $LogDir "smoke-$Stamp.txt"
    $lines = [System.Collections.Generic.List[string]]::new()
    $lines.Add("exe   : $distExe")
    $lines.Add("time  : $(Get-Date -Format o)")
    $proc = Start-Process -FilePath $distExe -WorkingDirectory $distDir -PassThru
    $lines.Add("pid   : $($proc.Id)")
    $title = ''
    for ($i = 0; $i -lt 20; $i++) {
        Start-Sleep -Milliseconds 500
        $proc.Refresh()
        if ($proc.HasExited) { break }
        if ($proc.MainWindowTitle) { $title = $proc.MainWindowTitle; break }
    }
    $lines.Add("window title : $title")
    Start-Sleep -Seconds 1
    $proc.Refresh()
    $alive = -not $proc.HasExited
    $lines.Add("still running after  ~12s : $alive")
    if ($proc.HasExited) {
        $lines.Add("exit code    : $($proc.ExitCode)")
        $verdict = if ($proc.ExitCode -eq 1 -and $title -match 'FATAL ERROR') { 'PASS(缺素材提示)' } else { 'CHECK' }
    }
    else {
        $lines.Add('exit code    : (process still alive, message box blocking)')
        $verdict = if ($title -match 'FATAL ERROR') { 'PASS(缺素材提示)' } else { 'CHECK' }
        Stop-Process -Id $proc.Id -Force
        $lines.Add('action       : killed after observation')
    }
    $lines.Add("verdict      : $verdict")
    $lines | Set-Content -LiteralPath $smokeLog -Encoding utf8
    $lines | ForEach-Object { Write-Host "    $_" }
    Write-Host "    日志: $smokeLog"
}

exit 0
