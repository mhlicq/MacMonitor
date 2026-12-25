@echo off
setlocal enabledelayedexpansion

echo ========================================================
echo  MAC Layer Ethernet Studio - Qt 5.12 MinGW64 Build Script
echo ========================================================

set "QT_DIR=D:\Qt5.12\5.12.10\mingw73_64"
set "MINGW_DIR=D:\Qt5.12\Tools\mingw730_64"

if not exist "!QT_DIR!\bin\qmake.exe" (
    echo [ERROR] Cannot find Qt qmake at !QT_DIR!\bin\qmake.exe
    exit /b 1
)

set "PATH=!QT_DIR!\bin;!MINGW_DIR!\bin;!PATH!"

echo [1/3] Running qmake...
qmake.exe MacMonitor.pro -spec win32-g++ "CONFIG+=release"
if %errorlevel% neq 0 (
    echo [ERROR] qmake failed!
    exit /b %errorlevel%
)

echo [2/3] Building application with mingw32-make...
mingw32-make.exe -j4
if %errorlevel% neq 0 (
    echo [ERROR] Compilation failed!
    exit /b %errorlevel%
)

echo [3/3] Build finished successfully!
echo Executable location: release\MacMonitor.exe
echo ========================================================

