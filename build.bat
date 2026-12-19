@echo off
rem Builds s2c with the Visual Studio C compiler, CMake and Ninja.
rem SDL2 comes from vcpkg; set VCPKG_ROOT if it is not in ..\vcpkg.
setlocal

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
	echo Visual Studio was not found.
	exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
	echo No Visual Studio installation with the C++ tools was found.
	exit /b 1
)

rem vcvars64 points VCPKG_ROOT at Visual Studio's own copy, which has no
rem packages installed, so decide which vcpkg to use before calling it.
set "S2C_VCPKG=%VCPKG_ROOT%"
if not defined S2C_VCPKG set "S2C_VCPKG=%~dp0..\vcpkg"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "VCPKG_ROOT=%S2C_VCPKG%"

cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo ^
	-DCMAKE_C_COMPILER=cl ^
	-DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" || exit /b 1
cmake --build "%~dp0build" || exit /b 1
