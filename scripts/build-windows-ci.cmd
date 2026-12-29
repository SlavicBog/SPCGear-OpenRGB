@echo off
setlocal
cd /d "%~dp0..\plugin"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio Installer not found.
  exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -version "[17.0,18.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT (
  echo Visual Studio 2022 C++ tools not found.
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
