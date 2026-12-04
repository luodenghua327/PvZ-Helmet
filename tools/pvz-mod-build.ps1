#requires -Version 5.1
<#
	pvz-mod-build.ps1 —— 编译 PvZ-Portable 改版（Windows x64，静态链接）

	用法：
		powershell -NoProfile -File tools\pvz-mod-build.ps1
		powershell -NoProfile -File tools\pvz-mod-build.ps1 -Dist   # 编译后复制到 build\windows\dist

	说明：
		* 必须经 vcvars64.bat 进入 MSVC 环境，否则 cl.exe 找不到标准库头（C1083 cstdint）。
		* 构建树 build\windows\cmake 已配置（Ninja + vcpkg x64-windows-static），增量编译。
		* 新增 .cpp 会自动触发 CMake 重配（CMakeLists 用 file(GLOB ...)）。
#>

param(
	[switch]$Dist
)

$ErrorActionPreference = 'Stop'

$repo      = Split-Path -Parent $PSScriptRoot
$vcvars    = 'D:\vs\VC\Auxiliary\Build\vcvars64.bat'
$cmake     = 'D:\vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$buildDir  = Join-Path $repo 'build\windows\cmake'
$distDir   = Join-Path $repo 'build\windows\dist'

foreach ($p in @($vcvars, $cmake, $buildDir)) {
	if (-not (Test-Path $p)) { throw "缺少构建前提：$p" }
}

$inner = 'call "{0}" >nul 2>&1 && "{1}" --build "{2}"' -f $vcvars, $cmake, $buildDir
Write-Host "构建：$buildDir" -ForegroundColor Cyan
& cmd.exe /c $inner
if ($LASTEXITCODE -ne 0) { throw "构建失败（exit $LASTEXITCODE）" }

$exe = Join-Path $buildDir 'pvz-portable.exe'
if (-not (Test-Path $exe)) { throw "没有生成 exe：$exe" }
Write-Host ("构建成功：{0}（{1:N1} MB）" -f $exe, ((Get-Item $exe).Length / 1MB)) -ForegroundColor Green

if ($Dist) {
	New-Item -ItemType Directory -Force -Path $distDir | Out-Null
	Copy-Item $exe (Join-Path $distDir 'pvz-portable.exe') -Force
	Write-Host "已复制到：$distDir" -ForegroundColor Green
	$pak = Join-Path $distDir 'main.pak'
	$prop = Join-Path $distDir 'properties'
	if (-not (Test-Path $pak))  { Write-Warning "dist 里缺 main.pak（需玩家自备，见 docs/22-portable-mod-build.md §5）" }
	if (-not (Test-Path $prop)) { Write-Warning "dist 里缺 properties/（可从 main.pak 导出，见 docs/22 §5）" }
}
