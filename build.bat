@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1
cd /d "%~dp0"
C:\Qt\6.10.0\msvc2022_64\bin\qmake.exe WindyNotePad.pro -spec win32-msvc
if %errorlevel% neq 0 exit /b %errorlevel%
nmake
