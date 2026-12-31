@echo off
rem Builds build\version.dll. Needs Zig 0.17.1 (https://ziglang.org), or: pip install ziglang==0.17.1
rem and set ZIG=python -m ziglang
setlocal
cd /d "%~dp0"
if not defined ZIG set ZIG=zig
set TARGET=-target x86-windows-gnu -mcpu=i686
if not exist build mkdir build
%ZIG% cc %TARGET% -Os -Wall -Wextra -Werror -fno-builtin -fno-stack-protector -fno-sanitize=all -c -o build\main.o src\main.c || exit /b 1
%ZIG% cc %TARGET% -s -nostdlib -shared -Wl,--entry,DllMain@12 -o build\version.dll build\main.o src\version.def -lkernel32 -luser32 || exit /b 1
%ZIG% cc %TARGET% -O1 -o build\forward_test.exe test\forward_test.c || exit /b 1
build\forward_test.exe build\version.dll || exit /b 1
echo Built build\version.dll
