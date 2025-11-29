@echo off
echo 清理构建文件...

:: 删除构建目录
if exist "build" (
    rmdir /s /q build
    echo 删除 build 目录
)

:: 删除输出目录
if exist "bin" (
    rmdir /s /q bin
    echo 删除 bin 目录
)

if exist "debug" (
    rmdir /s /q debug
    echo 删除 debug 目录
)

if exist "release" (
    rmdir /s /q release
    echo 删除 release 目录
)

:: 删除临时文件
del /q *.user 2>nul
del /q Makefile 2>nul
del /q Makefile.* 2>nul

echo.
echo 清理完成!
pause