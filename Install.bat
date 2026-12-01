@echo off
rem Double-click to install. Asks for your Jade Empire (Xbox) disc image, then builds the port in this folder.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
