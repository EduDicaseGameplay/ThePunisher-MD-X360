@echo off
rem The Punisher: the base's kit on the PC (VS 2022 Build Tools: clang, CMake, Ninja): translates
rem the game and builds it. Usage: pckit.bat [extra kit.mjs arguments]
setlocal
set VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set PATH=%VS%\VC\Tools\Llvm\x64\bin;%PATH%
set CFLAGS=-D_USE_MATH_DEFINES -D_CRT_SECURE_NO_WARNINGS
set CXXFLAGS=-D_USE_MATH_DEFINES -D_CRT_SECURE_NO_WARNINGS
cd /d "%~dp0..\..\referencias\Streets-Of-Rage-Recomp" || exit /b 1
node tools\kit.mjs punisher %*
