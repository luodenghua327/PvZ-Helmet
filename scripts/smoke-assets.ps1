<#
.SYNOPSIS
    用指定素材目录启动 pvz-portable.exe，观察窗口/截图/退出码，然后结束进程。
.DESCRIPTION
    用于"素材兼容性验证"：不修改任何素材，只读取。
    -ResDir 既可以指向含 main.pak 的目录，也可以指向"解包资源树"（含 images/ properties/ reanim/ ...）。

.EXAMPLE
    powershell -File scripts\smoke-assets.ps1 -ResDir "run\cn-pak" -Tag cn-pak -WaitSeconds 15
.EXAMPLE
    powershell -File scripts\smoke-assets.ps1 -ResDir "build\f0\tv-apk\assets\files" -Tag tv-loose
#>
param(
    [Parameter(Mandatory = $true)][string]$ResDir,
    [string]$Exe = 'build\windows\dist\pvz-portable.exe',
    [string]$Tag = 'test',
    [int]$WaitSeconds = 12,
    [int]$KillAfterSeconds = 2,
    [string]$OutDir = 'build\logs'
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing

$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
$exePath = (Resolve-Path $Exe).Path
$resPath = (Resolve-Path $ResDir).Path
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$png = Join-Path $OutDir "screen-$Tag-$stamp.png"

function Shot([string]$path) {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save($path)
    $g.Dispose(); $bmp.Dispose()
}

Write-Host "exe    : $exePath"
Write-Host "resdir : $resPath"
$p = Start-Process -FilePath $exePath -ArgumentList @('-resdir', $resPath) -PassThru -WorkingDirectory $repo
$title = ''
for ($i = 0; $i -lt $WaitSeconds * 2; $i++) {
    Start-Sleep -Milliseconds 500
    $p.Refresh()
    if ($p.HasExited) { break }
    if ($p.MainWindowTitle) { $title = $p.MainWindowTitle }
}
$p.Refresh()
Write-Host "title  : '$title'"
Write-Host "exited : $($p.HasExited)"
if (-not $p.HasExited) {
    Shot $png
    Write-Host "shot   : $png"
    Start-Sleep -Seconds $KillAfterSeconds
    $p.Refresh()
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; Write-Host 'action : killed' }
}
else {
    Write-Host "exit   : $($p.ExitCode)"
}
