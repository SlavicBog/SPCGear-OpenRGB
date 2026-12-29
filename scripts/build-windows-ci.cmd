@echo off
setlocal
cd /d "%~dp0..\plugin"
if not defined VSROOT (
  echo VSROOT must point to a Visual Studio 2022 installation.
  exit /b 1
)
if not exist "%VSROOT%\Common7\Tools\VsDevCmd.bat" (
  echo Visual Studio developer command prompt not found.
  exit /b 1
)
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 || exit /b 1
if not defined QT_QMAKE (
  echo Set QT_QMAKE to the Qt 6.8.3 MSVC x64 qmake.exe path.
  exit /b 1
)
call test.cmd || exit /b 1
"%QT_QMAKE%" -v || exit /b 1
"%QT_QMAKE%" SPCGear.pro CONFIG+=release || exit /b 1
nmake || exit /b 1
if not exist "release\OpenRGBSPCGearPlugin.dll" (
  echo Build output missing.
  exit /b 1
)
