@echo off
rem Build constool with the newest installed Visual Studio (MSVC x64), CMake and Ninja.
rem Usage: build.bat [Release|Debug] [extra cmake --build args]
setlocal
set "CFG=%~1"
if "%CFG%"=="" set "CFG=Release"
set "VSLANG=1033"

set "VSDIR="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
  for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
)
if "%VSDIR%"=="" if exist "D:\Microsoft Visual Studio\2026\Community" set "VSDIR=D:\Microsoft Visual Studio\2026\Community"
if "%VSDIR%"=="" if exist "D:\Microsoft Visual Studio\2022\Community" set "VSDIR=D:\Microsoft Visual Studio\2022\Community"
if "%VSDIR%"=="" (
  echo [build] Visual Studio with C++ tools not found.
  exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul || (echo [build] vcvars64 failed & exit /b 1)

cd /d "%~dp0"
if not exist "build\%CFG%\build.ninja" (
  cmake -S . -B "build\%CFG%" -G Ninja -DCMAKE_BUILD_TYPE=%CFG% || exit /b 1
)
cmake --build "build\%CFG%" %2 %3 %4 || exit /b 1
echo [build] OK: build\%CFG%
