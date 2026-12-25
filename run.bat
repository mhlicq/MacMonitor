@echo off
set "QT_DIR=D:\Qt5.12\5.12.10\mingw73_64"
set "PATH=%QT_DIR%\bin;%PATH%"

if exist "release\MacMonitor.exe" (
    start "" "release\MacMonitor.exe"
) else if exist "MacMonitor.exe" (
    start "" "MacMonitor.exe"
) else (
    echo [ERROR] MacMonitor.exe not found! Please run build.bat first.
    pause
)
