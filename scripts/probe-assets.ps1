<#
.SYNOPSIS
    启动 pvz-portable.exe 用指定素材目录，读窗口标题与对话框文本（用于素材兼容性探测）。
.DESCRIPTION
    不修改素材；启动后等待 N 秒，枚举该进程的窗口与对话框文本，输出到 stdout，
    然后结束进程。用于"缺哪个 IMAGE_* / 资源"的快速迭代。
.EXAMPLE
    powershell -File scripts\probe-assets.ps1 -ResDir build\f0\tv-runtime -Seconds 8
#>
param(
    [Parameter(Mandatory = $true)][string]$ResDir,
    [string]$Exe = 'build\windows\dist\pvz-portable.exe',
    [int]$Seconds = 8,
    [switch]$KeepAlive
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo

if (-not ('PvzpWinProbe' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Text;
using System.Runtime.InteropServices;
using System.Collections.Generic;
public class PvzpWinProbe {
  public delegate bool EnumProc(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr p);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr parent, EnumProc cb, IntPtr p);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
  public static List<string> Dump(int targetPid) {
    var res = new List<string>();
    EnumWindows((h,p) => {
      int pid; GetWindowThreadProcessId(h, out pid);
      if (pid == targetPid) {
        var t = new StringBuilder(512); GetWindowText(h,t,t.Capacity);
        if (t.Length > 0) {
          var c = new StringBuilder(256); GetClassName(h,c,c.Capacity);
          res.Add(string.Format("[{0}] {1}", c, t));
        }
        EnumChildWindows(h, (ch,cp) => {
          var ct = new StringBuilder(4096); GetWindowText(ch,ct,ct.Capacity);
          if (ct.Length > 0) res.Add("    " + ct.Replace("\r\n"," / ").Replace("\n"," / "));
          return true;
        }, IntPtr.Zero);
      }
      return true;
    }, IntPtr.Zero);
    return res;
  }
}
'@
}

$exePath = (Resolve-Path $Exe).Path
$resPath = (Resolve-Path $ResDir).Path
$p = Start-Process -FilePath $exePath -ArgumentList @('-resdir', $resPath) -PassThru
Start-Sleep -Seconds $Seconds
$p.Refresh()
Write-Host "pid    : $($p.Id)"
Write-Host "exited : $($p.HasExited)"
Write-Host "title  : $($p.MainWindowTitle)"
if (-not $p.HasExited) {
    [PvzpWinProbe]::Dump($p.Id) | ForEach-Object { Write-Host $_ }
}
if (-not $KeepAlive -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force }
