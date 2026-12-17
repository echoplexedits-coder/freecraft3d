@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>&1
if errorlevel 1 (
 for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
)
cl /nologo /EHsc /O2 /std:c++17 /MT Highlands.cpp user32.lib gdi32.lib /Fe:Highlands.exe
if errorlevel 1 exit /b 1
start "" /wait Highlands.exe --check
exit /b %errorlevel%
