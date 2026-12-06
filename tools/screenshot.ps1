# Capture a top-level window (found by title substring) to a PNG file.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\screenshot.ps1 -Title "constool" -Out shot.png [-List]
param(
    [string]$Title = "constool",
    [string]$Out = "shot.png",
    [switch]$List,
    [int]$DelayMs = 300
)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class CtWin {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
    [DllImport("dwmapi.dll")] public static extern int DwmGetWindowAttribute(IntPtr h, int attr, out RECT r, int size);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    public static List<KeyValuePair<IntPtr, string>> Windows() {
        var list = new List<KeyValuePair<IntPtr, string>>();
        EnumWindows((h, l) => {
            if (!IsWindowVisible(h)) return true;
            var sb = new StringBuilder(512);
            GetWindowTextW(h, sb, 512);
            if (sb.Length > 0) list.Add(new KeyValuePair<IntPtr, string>(h, sb.ToString()));
            return true;
        }, IntPtr.Zero);
        return list;
    }
}
"@
[CtWin]::SetProcessDPIAware() | Out-Null
$wins = [CtWin]::Windows()
if ($List) { $wins | ForEach-Object { "{0}`t{1}" -f $_.Key, $_.Value }; exit 0 }
$match = $wins | Where-Object { $_.Value -like "*$Title*" } | Select-Object -First 1
if (-not $match) { Write-Error "window not found: $Title"; exit 1 }
$h = $match.Key
if ([CtWin]::IsIconic($h)) { [CtWin]::ShowWindow($h, 9) | Out-Null }
[CtWin]::SetForegroundWindow($h) | Out-Null
Start-Sleep -Milliseconds $DelayMs
$r = New-Object CtWin+RECT
if ([CtWin]::DwmGetWindowAttribute($h, 9, [ref]$r, 16) -ne 0) { [CtWin]::GetWindowRect($h, [ref]$r) | Out-Null }
$w = $r.R - $r.L; $hgt = $r.B - $r.T
$bmp = New-Object System.Drawing.Bitmap $w, $hgt
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($r.L, $r.T, 0, 0, (New-Object System.Drawing.Size $w, $hgt))
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
"saved $Out ($w x $hgt) from '$($match.Value)'"
