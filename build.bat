@echo off
chcp 65001 >nul
title Industrial Monitor Build System

echo ========================================
echo   工业生产监控系统构建脚本
echo ========================================

:: 检查Qt环境
where qmake >nul 2>&1
if %errorlevel% neq 0 (
    echo 错误: 未找到 qmake，请确保Qt已正确安装并添加到PATH环境变量
    echo.
    echo 请设置Qt环境变量，例如:
    echo set PATH=C:\Qt\5.15.2\msvc2019_64\bin;%PATH%
    pause
    exit /b 1
)

:: 显示Qt版本
echo 检测到Qt环境:
qmake -v

:: 创建构建目录
if not exist "build" mkdir build
if not exist "bin" mkdir bin
if not exist "release" mkdir release
if not exist "debug" mkdir debug

echo.
echo 1. 生成Makefile...
qmake -o build/Makefile IndustrialMonitor.pro

echo.
echo 2. 编译项目...
cd build
nmake > build.log 2>&1

if %errorlevel% equ 0 (
    echo.
    echo ✅ 编译成功!
    echo.
    echo 输出文件位置:
    echo - 调试版本: debug\IndustrialMonitor.exe
    echo - 发布版本: release\IndustrialMonitor.exe
    echo.
    echo 构建日志: build\build.log
) else (
    echo.
    echo ❌ 编译失败!
    echo 请查看 build\build.log 文件了解详细错误信息
)

cd ..
echo.
pause