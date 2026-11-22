@echo off
rem Compile-only syntax/semantic check of individual source files (no linking).
rem Safe to run concurrently: each caller uses its own output directory tag.
rem Usage: tools\check.bat <tag> <file1.cpp> [file2.cpp ...]   (paths relative to repo root)
setlocal
set "ROOT=%~dp0.."
set "TAG=%~1"
if "%TAG%"=="" (echo usage: check.bat tag files... & exit /b 2)
shift
set "VSLANG=1033"
set "VSDIR="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
  for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
)
if "%VSDIR%"=="" set "VSDIR=D:\Microsoft Visual Studio\2026\Community"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || (echo vcvars64 failed & exit /b 1)
cd /d "%ROOT%"
set "OUT=build\check\%TAG%"
if not exist "%OUT%" mkdir "%OUT%"
set "FILES="
:collect
if "%~1"=="" goto run
set "FILES=%FILES% %1"
shift
goto collect
:run
cl /nologo /c /std:c++20 /utf-8 /W4 /permissive- /Zc:__cplusplus /Zc:preprocessor /EHsc /wd4100 /MT ^
   /DUNICODE /D_UNICODE /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS ^
   /Iinclude /Isrc /Fo"%OUT%\\" %FILES%
exit /b %ERRORLEVEL%
