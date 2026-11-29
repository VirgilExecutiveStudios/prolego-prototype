@echo off
setlocal
set "arch=%~1"
if "%arch%"=="" set "arch=arm64"
set "VSROOT="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT (echo Visual Studio C++ Build Tools are required. & exit /b 1)
call "%VSROOT%\VC\Auxiliary\Build\vcvarsall.bat" %arch%
if errorlevel 1 exit /b 1
cd /d "%~dp0"
if not exist bin mkdir bin
cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /W4 bridge.cpp /Fe:bin\prolego-engine.exe /Fo:bin\bridge.obj /link /SUBSYSTEM:CONSOLE
exit /b %errorlevel%
