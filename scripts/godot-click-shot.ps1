<#
.SYNOPSIS
    启动 Godot 工程 → 按给定顺序点击（客户区坐标）→ 截客户区图 → 结束进程。
.DESCRIPTION
    与 godot-client-shot.ps1 的区别：本脚本支持"点击序列"，用来验证交互（选卡→种植物等）。
    所有坐标都是**客户区坐标**（逻辑空间 1280×720，与项目 viewport 一致），
    脚本内部用 ClientToScreen 换算成屏幕坐标再点击，因此不受窗口位置影响。
    注意：本文件必须保存为 UTF-8 with BOM，否则 Windows PowerShell 5.1 会按 ANSI 解析并报错。
.EXAMPLE
    powershell -File scripts\godot-click-shot.ps1 -Project game2 -Clicks "366,68;635,420" -Out build\logs\click.png
#>
param(
    [string]$Project = 'game2',
    [string]$Godot = 'tools\godot\Godot_v4.7.2-stable_win64.exe',
    [string]$Resolution = '1280x720',
    # 点击序列，格式 "x,y;x,y;..."，客户区坐标
    [string]$Clicks = '',
    # 每步点击之间等待的毫秒数（留给 Godot 一帧以上时间处理输入）
    [int]$IntervalMs = 700,
    # 启动后先等多少秒再开始点击（等入场动画/资源加载）
    [int]$WarmupSeconds = 6,
    # 点击完成后等多少秒再截图
    [int]$AfterSeconds = 1,
    [string]$Out = 'build\logs\godot-click-shot.png',
    [string[]]$ExtraArgs = @()
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public class WinClick {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern int GetWindowTextLength(IntPtr h);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, ref RECT r);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
    public struct POINT { public int X; public int Y; }
    public struct RECT { public int Left, Top, Right, Bottom; }
    public static void MakeDpiAware() { try { SetProcessDPIAware(); } catch { } }
    public static IntPtr Find(uint pid) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((h, l) => {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && IsWindowVisible(h) && GetWindowTextLength(h) > 0) {
                var sb = new StringBuilder(512); GetWindowText(h, sb, 512);
                var title = sb.ToString();
                if (title.Contains("Godot") || title.Contains("PvZ")) { found = h; return false; }
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
    public static int[] ClientOrigin(IntPtr h) {
        var p = new POINT(); ClientToScreen(h, ref p);
        return new int[] { p.X, p.Y };
    }
    public static int[] ClientSize(IntPtr h) {
        var r = new RECT(); GetClientRect(h, ref r);
        return new int[] { r.Right, r.Bottom };
    }
    public static void Click(int x, int y) {
        SetCursorPos(x, y);
        System.Threading.Thread.Sleep(60);
        mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero); // LEFTDOWN
        System.Threading.Thread.Sleep(60);
        mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero); // LEFTUP
    }
}
'@

[WinClick]::MakeDpiAware() | Out-Null
$Godot = (Resolve-Path $Godot).Path
$Project = (Resolve-Path $Project).Path
$outDir = Split-Path -Parent ((Join-Path $repo $Out))
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$outPath = Join-Path $repo $Out

$argsList = @('--path', $Project, '--resolution', $Resolution, '--position', '0,0') + $ExtraArgs
$proc = Start-Process -FilePath $Godot -ArgumentList $argsList -PassThru
$hwnd = [IntPtr]::Zero
for ($i = 0; $i -lt 80; $i++) {
    Start-Sleep -Milliseconds 400
    $hwnd = [WinClick]::Find([uint32]$proc.Id)
    if ($hwnd -ne [IntPtr]::Zero) { break }
}
if ($hwnd -eq [IntPtr]::Zero) { throw '没找到游戏窗口' }
[WinClick]::SetForegroundWindow($hwnd) | Out-Null
Start-Sleep -Seconds $WarmupSeconds

$origin = [WinClick]::ClientOrigin($hwnd)
$size = [WinClick]::ClientSize($hwnd)
$cw = $size[0]; $ch = $size[1]
if ($cw -le 0 -or $ch -le 0) { throw "客户区尺寸异常: $cw x $ch" }
# 客户区 → 逻辑坐标缩放（窗口可能被系统缩放，例如 1280 窗口画在 853 像素上）
$sx = [double]$cw / 1280.0
$sy = [double]$ch / 720.0

foreach ($pair in ($Clicks -split ';')) {
    $xy = $pair.Trim()
    if ($xy -eq '') { continue }
    $parts = $xy.Split(',')
    if ($parts.Count -ne 2) { throw "点击坐标格式错误: $xy" }
    $lx = [double]$parts[0]
    $ly = [double]$parts[1]
    $px = $origin[0] + [int][Math]::Round($lx * $sx)
    $py = $origin[1] + [int][Math]::Round($ly * $sy)
    [WinClick]::Click($px, $py)
    Write-Host ("click logical({0},{1}) -> screen({2},{3})" -f $lx, $ly, $px, $py)
    Start-Sleep -Milliseconds $IntervalMs
}

Start-Sleep -Seconds $AfterSeconds
$bmp = New-Object System.Drawing.Bitmap $cw, $ch
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($origin[0], $origin[1], 0, 0, (New-Object System.Drawing.Size($cw, $ch)))
$g.Dispose()
$scaled = New-Object System.Drawing.Bitmap 1280, 720
$g2 = [System.Drawing.Graphics]::FromImage($scaled)
$g2.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g2.DrawImage($bmp, 0, 0, 1280, 720)
$g2.Dispose()
$scaled.Save($outPath)
$scaled.Dispose(); $bmp.Dispose()

Write-Host ("client={0}x{1} screenshot={2}" -f $cw, $ch, $outPath)
if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force }
