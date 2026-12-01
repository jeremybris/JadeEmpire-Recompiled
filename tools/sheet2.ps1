# Tiles analysis\<Name>-NNN.png (burst grabs) into contact sheets of 30, analysis\<Name>-sheetN.png, 6 across at 320 wide.
param([string]$Name = 'burst', [int]$Per = 30, [int]$Tile = 320)
Add-Type -AssemblyName System.Drawing
$dir = Join-Path (Split-Path $PSScriptRoot -Parent) 'analysis'
$files = @(Get-ChildItem $dir -Filter "$Name-???.png" | Sort-Object Name)
if (-not $files) { 'no grabs'; exit }
$probe = [System.Drawing.Image]::FromFile($files[0].FullName); $th = [int]($Tile * $probe.Height / $probe.Width); $probe.Dispose()
$font = New-Object System.Drawing.Font 'Arial', 9, ([System.Drawing.FontStyle]::Bold)
for ($s = 0; $s * $Per -lt $files.Count; $s++) {
    $part = $files[($s * $Per)..([math]::Min($files.Count, ($s + 1) * $Per) - 1)]
    $rows = [math]::Ceiling($part.Count / 6)
    $sheet = New-Object System.Drawing.Bitmap ($Tile * 6), ($rows * $th), ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [System.Drawing.Graphics]::FromImage($sheet); $i = 0
    foreach ($f in $part) {
        $img = [System.Drawing.Image]::FromFile($f.FullName); $x = ($i % 6) * $Tile; $y = [math]::Floor($i / 6) * $th
        $g.DrawImage($img, $x, $y, $Tile, $th); $img.Dispose()
        $g.FillRectangle([System.Drawing.Brushes]::Black, $x, $y, 30, 14); $g.DrawString(($f.BaseName -replace '.*-', ''), $font, [System.Drawing.Brushes]::Lime, $x, $y - 1)
        $i++
    }
    $sheet.Save((Join-Path $dir "$Name-sheet$s.png")); $g.Dispose(); "saved analysis\$Name-sheet$s.png"
}
