<#
.SYNOPSIS
    Godot 版 PvZ 工程的一键工具：重建素材 / 导入 / 运行 / 截图 / 校验。
.DESCRIPTION
    只做本地开发辅助，不修改 officialArchive 与 pak。
    素材由 tools/pvz-assets-pipeline.py 从玩家自备 main.pak 重建到 <Project>/assets，
    <Project>/mods/assets 下的同名文件会覆盖 pak 结果（TV 素材 / HD 卡片注入点）。

.EXAMPLE
    powershell -File scripts\godot-run.ps1 -Action assets      # 一条命令：pak->assets + 校验
    powershell -File scripts\godot-run.ps1 -Action import      # headless 导入
    powershell -File scripts\godot-run.ps1 -Action run         # 窗口运行
    powershell -File scripts\godot-run.ps1 -Action shot -Seconds 20   # 运行并截图
    powershell -File scripts\godot-run.ps1 -Action verify      # headless 跑 180 帧，统计缺失
#>
param(
    [ValidateSet('assets', 'import', 'run', 'shot', 'verify')]
    [string]$Action = 'run',
    [string]$Project = 'game',
    [string]$Pak = 'officialArchive\中文年度加强版完整版\main.pak',
    [string]$Godot = 'tools\godot\Godot_v4.7.2-stable_win64.exe',
    [string]$Resolution = '1280x720',
    [int]$Seconds = 18,
    [int]$Frames = 180,
    [string]$OutDir = 'build\logs'
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$Godot = (Resolve-Path $Godot).Path
$Project = (Resolve-Path $Project).Path
$Console = $Godot -replace '\.exe$', '_console.exe'

# pak 里存在"扩展名是 .png、内容是 JPEG"的记录，需要带 Pillow 的 Python 转码；找不到就退回 python。
function Resolve-Python {
    $candidates = @()
    if ($env:PVZ_PYTHON) { $candidates += $env:PVZ_PYTHON }
    $candidates += 'python'
    $dshPy = Join-Path $env:USERPROFILE '.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe'
    if (Test-Path $dshPy) { $candidates += $dshPy }
    foreach ($c in $candidates) {
        $prev = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        & $c -c 'import PIL' 2>&1 | Out-Null
        $code = $LASTEXITCODE
        $ErrorActionPreference = $prev
        if ($code -eq 0) { return $c }
    }
    Write-Host 'warn: 未找到带 Pillow 的 Python，伪装成 png 的 jpeg 会被换成透明占位'
    return 'python'
}
$Py = Resolve-Python

switch ($Action) {
    'assets' {
        if (-not (Test-Path $Pak)) { throw "缺 pak: $Pak（请放好你自己合法拥有的 main.pak）" }
        & $Py tools\pvz-assets-pipeline.py --project $Project --pak $Pak --apply
        if ($LASTEXITCODE -ne 0) { throw '素材管线失败' }
        & $Py tools\pvz-assets-pipeline.py --project $Project --pak $Pak --validate --strict
        if ($LASTEXITCODE -ne 0) { throw '校验未通过：仍有缺失素材' }
        Write-Host 'assets 重建 + 校验通过（占位素材仅本地验证用）'
    }
    'import' {
        $out = Join-Path $OutDir 'godot-import.txt'
        $err = Join-Path $OutDir 'godot-import.err.txt'
        $p = Start-Process -FilePath $Console -ArgumentList @('--headless', '--path', $Project, '--import') `
            -RedirectStandardOutput $out -RedirectStandardError $err -PassThru -Wait -NoNewWindow
        $all = (Get-Content $out) + (Get-Content $err)
        Write-Host ("import exit={0} missing={1} script_errors={2}" -f $p.ExitCode,
            ($all | Select-String 'Resource file not found').Count,
            ($all | Select-String 'SCRIPT ERROR').Count)
    }
    'run' {
        & $Godot --path $Project --resolution $Resolution
    }
    'shot' {
        Add-Type -AssemblyName System.Windows.Forms, System.Drawing
        $p = Start-Process -FilePath $Godot -ArgumentList @('--path', $Project, '--resolution', $Resolution, '--position', '0,0') -PassThru
        Start-Sleep -Seconds $Seconds
        $p.Refresh()
        Write-Host "title='$($p.MainWindowTitle)' exited=$($p.HasExited)"
        $bmp = New-Object System.Drawing.Bitmap 1280, 720
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.CopyFromScreen(0, 0, 0, 0, (New-Object System.Drawing.Size 1280, 720))
        $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
        $out = Join-Path (Resolve-Path $OutDir).Path "godot-shot-$stamp.png"
        $bmp.Save($out)
        $g.Dispose(); $bmp.Dispose()
        Write-Host "shot=$out"
        if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; Write-Host 'killed' }
    }
    'verify' {
        $out = Join-Path $OutDir 'godot-verify-out.txt'
        $err = Join-Path $OutDir 'godot-verify-err.txt'
        $p = Start-Process -FilePath $Console -ArgumentList @('--headless', '--path', $Project, '--quit-after', "$Frames") `
            -RedirectStandardOutput $out -RedirectStandardError $err -PassThru -Wait -NoNewWindow
        $all = (Get-Content $out) + (Get-Content $err)
        Write-Host ("verify exit={0} missing={1} script_errors={2}" -f $p.ExitCode,
            ($all | Select-String 'Resource file not found').Count,
            ($all | Select-String 'SCRIPT ERROR').Count)
        if ($p.ExitCode -ne 0) { throw 'verify 失败' }
    }
}
