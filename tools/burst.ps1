# Runs the port with a scripted pad and takes a burst of real screen grabs, for things that only show in motion and
# that the runtime's own (synchronous) frame capture does not reproduce.
#
# usage: powershell -File tools\burst.ps1 -From 61.5 -Count 80 -Every 100 -Name burst -Script analysis\input-walk.txt
#   -From   seconds after launch at which the burst starts
#   -Count  grabs to take, -Every milliseconds between them
#   grabs are saved as analysis\<Name>-NNN.png at 640 pixels wide, with the time in the log printed at the end
#
# With Windows HDR on, bright areas come out clipped to white in these grabs; shapes and positions are right.
param([double]$From = 60, [int]$Count = 60, [int]$Every = 100, [string]$Name = 'burst', [string]$Script = '', [switch]$Verbose2)
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class N4 { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i); }
'@
[void][N4]::SetProcessDPIAware(); $w = [N4]::GetSystemMetrics(0); $h = [N4]::GetSystemMetrics(1)
$root = Split-Path $PSScriptRoot -Parent; $out = $root   # the exe and its data are in the top folder
New-Item -ItemType Directory -Force (Join-Path $root 'analysis') | Out-Null   # where the images go
if (Get-Process JadeEmpire -ErrorAction SilentlyContinue) { 'The game is already running (someone may be playing): close it first.'; exit 1 }
$env:XBE_CAPTURE_DIR = ''; $env:XBE_VERBOSE = if ($Verbose2) { '1' } else { '' }
$env:JADE_INPUT_SCRIPT = if ($Script) { (Resolve-Path $Script).Path } else { '' }
$env:JADE_INPUT_T0 = [string][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
Remove-Item (Join-Path $root "analysis\$Name-*.png") -ErrorAction SilentlyContinue
Start-Process -FilePath (Join-Path $out 'JadeEmpire.exe') -WorkingDirectory $out
$start = Get-Date
$wait = $From - ((Get-Date) - $start).TotalSeconds
if ($wait -gt 0) { Start-Sleep -Milliseconds ([int]($wait * 1000)) }
$bmp = New-Object System.Drawing.Bitmap $w, $h; $g = [System.Drawing.Graphics]::FromImage($bmp)
$sw = [int](640); $sh = [int](640 * $h / $w)
$times = @()
for ($i = 0; $i -lt $Count; $i++) {
    $t0 = Get-Date
    $g.CopyFromScreen(0, 0, 0, 0, (New-Object System.Drawing.Size $w, $h))
    $times += [math]::Round(($t0 - $start).TotalSeconds, 2)
    $small = New-Object System.Drawing.Bitmap $bmp, $sw, $sh
    $small.Save((Join-Path $root ("analysis\{0}-{1:D3}.png" -f $Name, $i))); $small.Dispose()
    $spent = ((Get-Date) - $t0).TotalMilliseconds
    if ($spent -lt $Every) { Start-Sleep -Milliseconds ([int]($Every - $spent)) }
}
$g.Dispose(); $bmp.Dispose()
Stop-Process -Name JadeEmpire -Force -ErrorAction SilentlyContinue
"$Count grabs from $($times[0])s to $($times[-1])s"
