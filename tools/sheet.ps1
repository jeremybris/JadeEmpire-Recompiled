# Tiles analysis\<Name>-*.png into one labelled contact sheet, analysis\<Name>-sheet.png (3 across, 240 high each).
# -Shape is the width / height each frame is shown at: 1.333 as captured, 1.6 as a 16:10 display shows a frame
# drawn for the Widescreen setting.
param([string]$Name = 'run', [double]$Shape = 1.3333)
$tw = [int](240 * $Shape)
Add-Type -AssemblyName System.Drawing
$dir = Join-Path (Split-Path $PSScriptRoot -Parent) 'analysis'
$files = Get-ChildItem $dir -Filter "$Name-*.png" | Where-Object { $_.BaseName -match '-[\d.]+$' } | Sort-Object { [double]($_.BaseName -replace '.*-', '') }
if (-not $files) { 'no frames'; exit }
$rows = [math]::Ceiling($files.Count / 3)
$sheet = New-Object System.Drawing.Bitmap ($tw * 3), ($rows * 240), ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [System.Drawing.Graphics]::FromImage($sheet); $font = New-Object System.Drawing.Font 'Arial', 10, ([System.Drawing.FontStyle]::Bold)
$i = 0
foreach ($f in $files) {
    $img = [System.Drawing.Image]::FromFile($f.FullName); $x = ($i % 3) * $tw; $y = [math]::Floor($i / 3) * 240
    $g.DrawImage($img, $x, $y, $tw, 240); $img.Dispose()
    $label = ($f.BaseName -replace '.*-', '') + 's'
    $g.FillRectangle([System.Drawing.Brushes]::Black, $x, $y, 44, 16); $g.DrawString($label, $font, [System.Drawing.Brushes]::Lime, $x + 1, $y)
    $i++
}
$sheet.Save((Join-Path $dir "$Name-sheet.png")); $g.Dispose()
"saved analysis\$Name-sheet.png"
