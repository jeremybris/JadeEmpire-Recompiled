# Jade Empire (Xbox) recompilation - installer.
#
# Builds the PC port in this folder from YOUR OWN disc image of the game. No game files are downloaded or included.
#
#   powershell -ExecutionPolicy Bypass -File install.ps1 [-Iso "D:\path\Jade Empire.iso"]
#
# Without -Iso a file picker opens. Run it again at any time: finished steps are skipped.
param([string]$Iso = '')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$assets = Join-Path $root 'jade\assets'
# the port's configuration holds addresses inside this exact executable
$xbeSha256 = 'D1621D33B8F4F5E2134DAB1B9211F1DFEA7C9216F66D31E6036057E34824052E'

function Step([string]$text) { Write-Host ''; Write-Host "== $text" -ForegroundColor Cyan }
function Fail([string]$text) { Write-Host ''; Write-Host $text -ForegroundColor Red; exit 1 }

Step 'Checking this folder'
if ($root.Length -gt 110) {
    Fail "This folder's path is $($root.Length) characters long. The build fetches libraries with Git, which fails on long paths.`nMove the folder somewhere shorter (for example C:\Games\JadeEmpire) and run the installer again."
}
Write-Host $root

Step 'Checking build tools'
$missing = @()
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath } else { $null }
if (-not $vs) {
    $missing += 'Visual Studio 2022 Build Tools with "Desktop development with C++":' +
        "`n      winget install Microsoft.VisualStudio.2022.BuildTools --override `"--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive`""
}
$clang = (Test-Path (Join-Path $env:ProgramFiles 'LLVM\bin\clang++.exe')) -or ($vs -and (Test-Path (Join-Path $vs 'VC\Tools\Llvm\x64\bin\clang++.exe'))) -or (Get-Command clang++ -ErrorAction SilentlyContinue)
if (-not $clang) { $missing += "LLVM / Clang:`n      winget install LLVM.LLVM" }
$vsCmake = if ($vs) { Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake' } else { '' }
if (-not ((Get-Command cmake -ErrorAction SilentlyContinue) -or ($vs -and (Test-Path (Join-Path $vsCmake 'CMake\bin\cmake.exe'))))) {
    $missing += "CMake 3.25 or newer:`n      winget install Kitware.CMake"
}
if (-not ((Get-Command ninja -ErrorAction SilentlyContinue) -or ($vs -and (Test-Path (Join-Path $vsCmake 'Ninja\ninja.exe'))))) {
    $missing += "Ninja:`n      winget install Ninja-build.Ninja"
}
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { $missing += "Git:`n      winget install Git.Git" }
$python = $null
if (Get-Command py -ErrorAction SilentlyContinue) { $python = @('py', '-3') }
elseif (Get-Command python -ErrorAction SilentlyContinue) { $python = @('python') }
if (-not $python) { $missing += "Python 3:`n      winget install Python.Python.3.12" }
if ($missing) {
    Write-Host 'These are needed and were not found. Install them, open a new terminal, and run the installer again:' -ForegroundColor Yellow
    $missing | ForEach-Object { Write-Host "  - $_" }
    exit 1
}
Write-Host 'All found.'

Step 'Game files'
$xbe = Join-Path $assets 'default.xbe'
function XbeOk { (Test-Path $xbe) -and ((Get-FileHash $xbe -Algorithm SHA256).Hash -eq $xbeSha256) }
if ((XbeOk) -and (Test-Path (Join-Path $assets 'data'))) {
    Write-Host 'Already extracted.'
} else {
    if (-not $Iso) {
        Add-Type -AssemblyName System.Windows.Forms
        $dialog = New-Object System.Windows.Forms.OpenFileDialog
        $dialog.Title = 'Select your Jade Empire (Xbox) disc image'
        $dialog.Filter = 'Xbox disc image (*.iso)|*.iso|All files (*.*)|*.*'
        if ($dialog.ShowDialog() -ne 'OK') { Fail 'No disc image was selected.' }
        $Iso = $dialog.FileName
    }
    if (-not (Test-Path -LiteralPath $Iso)) { Fail "Disc image not found: $Iso" }
    Write-Host "Extracting $Iso (about 6.6 GB, a few minutes) ..."
    $pyArgs = @($python | Select-Object -Skip 1) + @('-I', (Join-Path $root 'tools\xiso.py'), 'extract', $Iso, $assets)
    & $python[0] @pyArgs | Out-Null
    if ($LASTEXITCODE -ne 0) { Fail 'The disc image could not be read. It must be an original Xbox disc image (a full dump or the game partition).' }
    if (-not (Test-Path $xbe)) { Fail 'The disc image has no default.xbe: it is not an Xbox game disc.' }
    if (-not (XbeOk)) {
        Fail ("This is not the supported release. The port is built for `"Jade Empire (USA, Europe) (En,Es,It)`", whose default.xbe has SHA-256`n  $xbeSha256`nYours has`n  " + (Get-FileHash $xbe -Algorithm SHA256).Hash)
    }
    Write-Host 'Extracted and verified.'
}

Step 'Building (the first build takes several minutes and downloads SDL, Zydis, toml++, Dear ImGui and the DirectX Shader Compiler)'
& cmd /c "`"$(Join-Path $root 'tools\build.bat')`""
if ($LASTEXITCODE -ne 0) { Fail 'The build failed. The messages above say where.' }

Step 'Save folder'
$saveDir = Join-Path $root 'hdd\E\UDATA\4d53006d'
New-Item -ItemType Directory -Force $saveDir | Out-Null
if (-not (Test-Path (Join-Path $root 'saves'))) { & cmd /c "mklink /J `"$(Join-Path $root 'saves')`" `"$saveDir`"" | Out-Null }
Write-Host (Join-Path $root 'saves')

Write-Host ''
Write-Host 'Done. Start the game with:' -ForegroundColor Green
Write-Host "  $(Join-Path $root 'JadeEmpire.exe')"
Write-Host 'The first start takes a little longer. F1 opens the graphics settings; README.md lists the controls.'
