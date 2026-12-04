<#
.SYNOPSIS
    启动 Godot 工程，按"客户区"截图并缩放到 1280x720，然后结束进程。
.DESCRIPTION
    本机 Godot 窗口受 Windows DPI 缩放影响（实测 client 853x480），直接截全屏会带桌面，
    所以这里用 Win32 找到游戏窗口、取 ClientRect + ClientToScreen 精确截图。
    截图统一缩放到 1280x720，方便与既有证据图对齐。
    注意：本文件必须保存为 UTF-8 with BOM，否则 Windows PowerShell 5.1 会按 ANSI 解析并报错。

.EXAMPLE
    powershell -File scripts\godot-client-shot.ps1 -Project game2 -Out build\logs\game2-r0.png
.EXAMPLE
    powershell -File scripts\godot-client-shot.ps1 -Project game2 -Out build\logs\demo.png -ExtraArgs --,--demo
#>
param(
    [string]$Project = 'game2',
    [string]$Godot = 'tools\godot\Godot_v4.7.2-stable_win64.exe',
    [int]$Seconds = 10,
    [string]$Out = 'build\logs\godot-client-shot.png',
    [string]$Resolution = '1280x720',
    # 追加参数，原样传给引擎，例如 --,--demo
    [string[]]$ExtraArgs = @()
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public class WinProbe {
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
                // 兼容两类工程标题：旧工程 "GodotPVZ-Dream (DEBUG)"、重写工程 "PvZ Modified (Rewrite) (DEBUG)"。
                if (title.Contains("Godot") || title.Contains("PvZ")) { found = h; return false; }
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
    public static int[] Client(IntPtr h) {
        var r = new RECT(); GetClientRect(h, ref r);
        var p = new POINT(); ClientToScreen(h, ref p);
        return new int[] { p.X, p.Y, r.Right, r.Bottom };
    }
}
'@

$Godot = (Resolve-Path $Godot).Path
$Project = (Resolve-Path $Project).Path
$outDir = Split-Path -Parent ((Join-Path $repo $Out))
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$outPath = Join-Path $repo $Out

[WinProbe]::MakeDpiAware() | Out-Null
$argsList = @('--path', $Project, '--resolution', $Resolution, '--position', '0,0') + $ExtraArgs
$proc = Start-Process -FilePath $Godot -ArgumentList $argsList -PassThru
$hwnd = [IntPtr]::Zero
for ($i = 0; $i -lt 80; $i++) {
    Start-Sleep -Milliseconds 400
    $hwnd = [WinProbe]::Find([uint32]$proc.Id)
    if ($hwnd -ne [IntPtr]::Zero) { break }
}
if ($hwnd -eq [IntPtr]::Zero) { throw '没找到游戏窗口' }
[WinProbe]::SetForegroundWindow($hwnd) | Out-Null
Start-Sleep -Seconds $Seconds
$rect = [WinProbe]::Client($hwnd)
$cw = $rect[2]; $ch = $rect[3]
if ($cw -le 0 -or $ch -le 0) { throw "客户区尺寸异常: $cw x $ch" }

$bmp = New-Object System.Drawing.Bitmap $cw, $ch
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($rect[0], $rect[1], 0, 0, (New-Object System.Drawing.Size($cw, $ch)))
$g.Dispose()

$scaled = New-Object System.Drawing.Bitmap 1280, 720
$g2 = [System.Drawing.Graphics]::FromImage($scaled)
$g2.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g2.DrawImage($bmp, 0, 0, 1280, 720)
$g2.Dispose()
$scaled.Save($outPath)
$scaled.Dispose(); $bmp.Dispose()

$title = $proc.MainWindowTitle
$proc.Refresh()
Write-Host ("title='{0}' client={1}x{2} shot={3}" -f $title, $cw, $ch, $outPath)
if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force }
