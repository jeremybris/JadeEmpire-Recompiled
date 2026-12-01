@echo off
rem Configures and builds the port. Output: JadeEmpire.exe in the folder above tools, with its DLLs and the compiler
rem folder it needs. Intermediate files stay in jade\out\build\release. install.ps1 runs this; run it again after
rem changing the sources.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto :novs
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 >nul 2>nul
set "VSCMAKE=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake"
rem tools already on PATH win; Visual Studio's own CMake, Ninja and Clang are the fallback
set "PATH=%PATH%;%VSCMAKE%\CMake\bin;%VSCMAKE%\Ninja;%VSDIR%\VC\Tools\Llvm\x64\bin"
if exist "%ProgramFiles%\LLVM\bin\clang++.exe" set "PATH=%ProgramFiles%\LLVM\bin;%PATH%"
if not exist "%~dp0..\jade\assets\default.xbe" goto :nogame
rem the exe finds the game through an assets folder beside it: a link to the project's own
if not exist "%~dp0..\assets" mklink /J "%~dp0..\assets" "%~dp0..\jade\assets" >nul
cd /d "%~dp0..\jade"
if not exist out\build\release\build.ninja cmake --preset release || exit /b 1
cmake --build out\build\release %* || exit /b 1
echo BUILD OK
exit /b 0

:novs
echo Visual Studio with the C++ build tools was not found.
exit /b 1

:nogame
echo jade\assets\default.xbe is missing: run install.ps1 with your disc image first.
exit /b 1
