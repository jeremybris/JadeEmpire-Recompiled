# Packs a player release from a finished build: JadeEmpire-Recompiled-<version>-Windows-x64.zip in the folder above
# tools. The system and processor are in the name so launchers (RecompLauncher) pick the file by them.
#
#   powershell -ExecutionPolicy Bypass -File tools\package.ps1 -Version v0.1.0
#
# The zip holds the runtime executable, the bundled compiler it rebuilds the game's code with, and an empty assets
# folder. It holds NO game code and NO game data: JadeEmpire.dll (translated from the game's executable) and the
# compiler's work folder are left out, and the executable builds that DLL on the player's PC from their own disc
# image at its first start.
param([Parameter(Mandatory = $true)][string]$Version)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$name = "JadeEmpire-Recompiled-$Version-Windows-x64"
$stageParent = Join-Path $env:TEMP "$name-stage"
$stage = Join-Path $stageParent $name
if (-not (Test-Path (Join-Path $root 'JadeEmpire.exe'))) { throw 'Build first (install.ps1 or tools\build.bat).' }

# the Visual C++ runtime beside the executables, so a PC without Visual Studio needs nothing more
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -property installationPath
$crt = Get-ChildItem (Join-Path $vs 'VC\Redist\MSVC') -Directory | Where-Object { $_.Name -match '^\d' } | Sort-Object Name -Descending |
    ForEach-Object { Get-ChildItem (Join-Path $_.FullName 'x64') -Directory -Filter 'Microsoft.VC*.CRT' } | Select-Object -First 1
if (-not $crt) { throw 'Visual C++ redistributable files not found in Visual Studio.' }

Remove-Item $stageParent -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $stage, (Join-Path $stage 'assets'), (Join-Path $stage 'compiler') | Out-Null
Copy-Item (Join-Path $root 'JadeEmpire.exe'), (Join-Path $root 'dxcompiler.dll'), (Join-Path $root 'dxil.dll') $stage
foreach ($dll in 'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') { Copy-Item (Join-Path $crt.FullName $dll) $stage }
# the compiler folder without its work folder (generated game code), without stray DLLs and without what a Linux
# build in the same folder left there
Get-ChildItem (Join-Path $root 'compiler') | Where-Object { $_.Name -notin 'work', 'llvm', 'xbe_recomp' -and $_.Extension -ne '.dll' } |
    ForEach-Object { Copy-Item $_.FullName (Join-Path $stage 'compiler') -Recurse }
foreach ($dll in 'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') { Copy-Item (Join-Path $crt.FullName $dll) (Join-Path $stage 'compiler') }
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'LICENSE.txt')
Copy-Item (Join-Path $root 'jade\sdk\THIRD_PARTY.txt'), (Join-Path $root 'jade\sdk\LICENSE') (Join-Path $stage 'compiler')
Copy-Item (Join-Path $root 'docs\README-release.txt') (Join-Path $stage 'README.txt')
# RecompLauncher reads this from the top of the zip, beside the executable: it must be in every release
Copy-Item (Join-Path $root 'recomplauncher.json') $stage
Set-Content (Join-Path $stage 'assets\PUT YOUR DISC IMAGE HERE.txt') "Copy your own Jade Empire (USA, Europe) (En,Es,It) Xbox disc image (.iso) into this folder, then start JadeEmpire.exe."

# nothing derived from the game may be in the package
$bad = Get-ChildItem $stage -Recurse -File | Where-Object { $_.Name -match '^JadeEmpire\.dll$|\.xbe$|\.iso$|^x86_recomp' -or $_.FullName -match '\\work\\|\\generated\\' }
if ($bad) { throw "Game-derived files in the package: $($bad.FullName -join ', ')" }

$zip = Join-Path $root "$name.zip"
Remove-Item $zip -ErrorAction SilentlyContinue
# Windows' own tar (bsdtar) writes the zip: Windows PowerShell's zip writers store names with backslashes, which
# unzippers on other systems mishandle
$tar = Join-Path $env:SystemRoot 'System32/tar.exe'
& $tar -a -c -f $zip -C $stageParent $name
if ($LASTEXITCODE -ne 0) { throw 'tar could not write the zip' }
Remove-Item $stageParent -Recurse -Force -ErrorAction SilentlyContinue
"$zip  $([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB"
