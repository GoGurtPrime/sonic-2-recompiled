@echo off
rem Compiles the given source files only (no linking), to check a translation
rem without touching the main build directory:  tools\check.bat src\game\foo.c ...
rem Other files may be half-written by someone else; this does not build them.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
set "ROOT=%~dp0.."
for /f "usebackq delims=" %%i in (`python -c "import tempfile;print(tempfile.mkdtemp(prefix='s2c_check_'))"`) do set "OUT=%%i"
python "%ROOT%\tools\gen_symbols.py" "%ROOT%\..\s2disasm\s2.lst" "%ROOT%\src" "%OUT%\s2_symbols.h" || exit /b 1
cl /nologo /Zs /std:c11 /W3 /wd4244 /wd4267 /wd4146 /wd4245 /D_CRT_SECURE_NO_WARNINGS /I"%OUT%" /I"%ROOT%\src\game" /I"%ROOT%\src\core" %*
set "RESULT=%ERRORLEVEL%"
rmdir /s /q "%OUT%"
exit /b %RESULT%
