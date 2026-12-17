@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=C:\Program Files\Epic Games\UE_5.7"
set "ENGINE=%UE_ROOT%\Engine"
set "PROJECT=%CD%\FreeCraft3D.uproject"
set "EDITOR=%ENGINE%\Binaries\Win64\UnrealEditor-Cmd.exe"
if not exist "%EDITOR%" (
 echo Unreal Editor missing. Set UE_ROOT to the UE 5.7 installation.
 exit /b 2
)
set "uebp_EngineSavedFolder=%CD%\Saved\Automation"
set "uebp_LogFolder=%CD%\Saved\Automation\Logs"
set "uebp_FinalLogFolder=%CD%\Saved\Automation\Final"
if not exist "%uebp_LogFolder%" mkdir "%uebp_LogFolder%"
for %%T in (FreeCraft3DEditor FreeCraft3D) do (
 call "%ENGINE%\Build\BatchFiles\Build.bat" %%T Win64 Development -Project="%PROJECT%" -NoUBA -NoPCH -NoDebugInfo -MaxParallelActions=2 -WaitMutex
 if errorlevel 1 exit /b 3
)
"%EDITOR%" "%PROJECT%" -ExecutePythonScript="%CD%\Content\Python\build_content.py" -unattended -NoSplash -nosound -nop4 -stdout -abslog="%CD%\Saved\Automation\Assets.log"
if errorlevel 1 exit /b 4
for %%A in (M_Strata.uasset M_Tide.uasset BP_Ranger.uasset Highlands.umap) do (
 if not exist "Content\Frontier\%%A" (
  echo Missing %%A. Check Saved\Automation\Assets.log before packaging.
  exit /b 5
 )
)
call "%ENGINE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJECT%" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -cook -unattended
if errorlevel 1 exit /b 6
if not exist "Saved\Cooked\Windows\FreeCraft3D\Metadata\DevelopmentAssetRegistry.bin" (
 echo Cooking did not produce a Windows development asset registry.
 exit /b 7
)
call "%ENGINE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJECT%" -noP4 -platform=Win64 -clientconfig=Development -skipbuild -skipcook -stage -pak -archive -archivedirectory="%CD%\Saved\WindowsBuild" -unattended
if errorlevel 1 exit /b 8
if not exist "Saved\WindowsBuild\Windows\FreeCraft3D.exe" exit /b 9
if not exist "Saved\WindowsBuild\Windows\FreeCraft3D\Content\Paks\*.pak" exit /b 10
echo Windows build ready in Saved\WindowsBuild\Windows
exit /b 0
