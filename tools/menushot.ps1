# Opens the in-game graphics menu (F1) at a given time and saves a DPI-aware screen grab as analysis\<Name>.png.
# The menu is drawn after the game's own frame, so tools\capture.ps1 cannot show it. With Windows HDR on, bright
# parts of the game behind the menu come out clipped to white in the grab; positions and the menu itself are right.
param([int]$Wait = 34, [string]$Name = 'menu', [int[]]$Keys = @(0x70), [string]$Script = '')
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class N3 {
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
}
'@
[void][N3]::SetProcessDPIAware(); $w = [N3]::GetSystemMetrics(0); $h = [N3]::GetSystemMetrics(1)
$root = Split-Path $PSScriptRoot -Parent; $out = $root   # the exe and its data are in the top folder
New-Item -ItemType Directory -Force (Join-Path $root 'analysis') | Out-Null   # where the images go
if (Get-Process JadeEmpire -ErrorAction SilentlyContinue) { 'The game is already running (someone may be playing): close it first.'; exit 1 }
$env:XBE_CAPTURE_DIR = ''; $env:JADE_INPUT_SCRIPT = if ($Script) { (Resolve-Path $Script).Path } else { '' }
$env:JADE_INPUT_T0 = [string][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()   # script times run on through the game's relaunches
Start-Process -FilePath (Join-Path $out 'JadeEmpire.exe') -WorkingDirectory $out
Start-Sleep -Seconds $Wait
$game = Get-Process JadeEmpire -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
if (-not $game) { 'the game is not running'; exit }
foreach ($k in $Keys) {
    [void][N3]::PostMessage($game.MainWindowHandle, 0x100, [IntPtr]$k, [IntPtr]0)
    [void][N3]::PostMessage($game.MainWindowHandle, 0x101, [IntPtr]$k, [IntPtr]0)
    Start-Sleep -Milliseconds 400
}
Start-Sleep -Seconds 1
$bmp = New-Object System.Drawing.Bitmap $w, $h; $g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen(0, 0, 0, 0, (New-Object System.Drawing.Size $w, $h))
$small = New-Object System.Drawing.Bitmap $bmp, 1280, ([int](1280 * $h / $w)); $small.Save((Join-Path $root "analysis\$Name.png"))
$g.Dispose(); $bmp.Dispose(); $small.Dispose()
Stop-Process -Name JadeEmpire -Force -ErrorAction SilentlyContinue
"saved analysis\$Name.png"
