# 打包 game2（PvZ 重写版）
#
# 两种产物：
#   -Mode pck     导出单个资源包 build\dist\game.pck（需要 Godot 编辑器二进制即可，无需导出模板）
#   -Mode portable（默认）导出 game.pck 并组装便携目录 build\dist\PvZ-Rewrite\
#                  （引擎二进制 + game.pck + 启动脚本）
#   -Mode exe     用官方导出模板导出真正的单文件 exe（需先把 export templates 装到
#                 %APPDATA%\Godot\export_templates\4.7.2.stable\）
#
# 用法：
#   pwsh -File tools\pack-game.ps1                # 便携目录
#   pwsh -File tools\pack-game.ps1 -Mode pck      # 只出 pck
#   pwsh -File tools\pack-game.ps1 -Mode exe      # 单文件 exe（需模板）
param(
    [ValidateSet('pck', 'portable', 'exe')]
    [string]$Mode = 'portable',
    [string]$Godot = 'tools\godot\Godot_v4.7.2-stable_win64_console.exe',
    [string]$Dist = 'build\dist'
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location $root

function Find-GodotGui {
    param([string]$Console)
    $dir = Split-Path $Console -Parent
    $gui = Join-Path $dir ((Split-Path $Console -Leaf).Replace('_console', ''))
    if (Test-Path $gui) { return (Resolve-Path $gui).Path }
    return $null
}

Write-Host "== 1/4 导入资源（生成 .godot/imported）" -ForegroundColor Cyan
& $Godot --headless --path game2 --import
if ($LASTEXITCODE -ne 0) { throw "导入失败 exit=$LASTEXITCODE" }

Write-Host "== 2/4 导出资源包 game.pck" -ForegroundColor Cyan
New-Item -ItemType Directory -Force -Path $Dist | Out-Null
$pck = Join-Path $Dist 'game.pck'
if (Test-Path $pck) { Remove-Item $pck -Force }
& $Godot --headless --path game2 --export-pack 'Windows Desktop' ("..\" + ((Resolve-Path $Dist).Path.Substring((Resolve-Path $root).Path.Length + 1) + '\game.pck'))
if (-not (Test-Path $pck)) { throw "导出 pck 失败" }
$pckMb = (Get-Item $pck).Length / 1MB
Write-Host ("   game.pck = {0:N1} MB" -f $pckMb) -ForegroundColor Green

if ($Mode -eq 'pck') {
    Write-Host "完成：$pck" -ForegroundColor Green
    return
}

if ($Mode -eq 'exe') {
    $tplDir = Join-Path $env:APPDATA 'Godot\export_templates\4.7.2.stable'
    if (-not (Test-Path $tplDir)) {
        throw "未安装导出模板：$tplDir（下载 Godot_v4.7.2-stable_export_templates.tpz 解压到 %APPDATA%\Godot\export_templates\4.7.2.stable\）"
    }
    $exe = Join-Path $Dist 'PvZ-Rewrite.exe'
    if (Test-Path $exe) { Remove-Item $exe -Force }
    & $Godot --headless --path game2 --export-release 'Windows Desktop' ("..\" + ((Resolve-Path $Dist).Path.Substring((Resolve-Path $root).Path.Length + 1) + '\PvZ-Rewrite.exe'))
    if (-not (Test-Path $exe)) { throw "导出 exe 失败" }
    Write-Host ("完成：{0} ({1:N1} MB)" -f $exe, ((Get-Item $exe).Length / 1MB)) -ForegroundColor Green
    return
}

Write-Host "== 3/4 组装便携目录" -ForegroundColor Cyan
$portable = Join-Path $Dist 'PvZ-Rewrite'
if (Test-Path $portable) { Remove-Item $portable -Recurse -Force }
New-Item -ItemType Directory -Force -Path $portable | Out-Null
Copy-Item $pck (Join-Path $portable 'game.pck')

$gui = Find-GodotGui $Godot
if ($null -eq $gui) { throw "找不到 GUI 版引擎二进制（与 $Godot 同目录、去掉 _console 后缀）" }
Copy-Item $gui (Join-Path $portable 'PvZRewrite.exe')

$bat = @'
@echo off
cd /d "%~dp0"
start "" "PvZRewrite.exe" --main-pack "%~dp0game.pck" %*
'@
Set-Content -Path (Join-Path $portable '启动游戏.bat') -Value $bat -Encoding OEM

$readme = @'
PvZ 重写版（game2）便携包
=========================

运行：双击 启动游戏.bat

说明：
  PvZRewrite.exe  Godot 4.7.2 引擎（编辑器二进制，用作运行时）
  game.pck        整个游戏（脚本 + 场景 + 资源）打包成一个文件
  启动游戏.bat    以 --main-pack 载入 game.pck

注：本包内含从官方游戏资源重建的美术/音效，仅用于个人学习与非商业用途，请勿再分发。
'@
Set-Content -Path (Join-Path $portable 'README.txt') -Value $readme -Encoding UTF8

Write-Host "== 4/4 完成" -ForegroundColor Cyan
$total = (Get-ChildItem $portable -Recurse -File | Measure-Object -Sum Length)
Write-Host ("   目录：{0}" -f $portable) -ForegroundColor Green
Write-Host ("   文件数 {0}，共 {1:N1} MB" -f $total.Count, ($total.Sum / 1MB)) -ForegroundColor Green
