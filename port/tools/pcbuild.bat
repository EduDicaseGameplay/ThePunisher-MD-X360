@echo off
rem The Punisher: PC build with the same runtime as the console (port\runtime\src copied into the
rem base). Run port\tools\pckit.bat once first. VS 2022 Build Tools: clang, CMake, Ninja.
setlocal
set VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || exit /b 1
set PATH=%VS%\VC\Tools\Llvm\x64\bin;%PATH%
set REF=%~dp0..\..\referencias\Streets-Of-Rage-Recomp
copy /y "%~dp0..\runtime\src\*" "%REF%\runtime\src\" >nul || exit /b 1
rem punisher.c (the remembered fighter choice) goes into the base's list of runtime files once.
powershell -NoProfile -Command "$f='%REF%\CMakeLists.txt'; $t=[IO.File]::ReadAllText($f); if ($t -notmatch 'runtime/src/punisher\.c') { $t=[regex]::Replace($t, '(\r?\n[ \t]*)runtime/src/main\.c', '$1runtime/src/main.c$1runtime/src/punisher.c'); [IO.File]::WriteAllText($f, $t) }" || exit /b 1
cd /d "%REF%" || exit /b 1
cmake --build build/punisher
