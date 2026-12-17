@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=C:\Program Files\Epic Games\UE_5.5"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" exit /b 2
call "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0FreeCraft3D.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="%~dp0Saved\WindowsBuild"
exit /b %errorlevel%
