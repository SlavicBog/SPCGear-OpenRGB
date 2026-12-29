@echo off
cd /d "%~dp0"
if not exist OpenRGB-master\OpenRGBPluginInterface.h (echo Extract OpenRGB-master source folder here first.& exit /b 1)
"C:\Qt\6.8.3\msvc2022_64\bin\qmake.exe" SPCGear.pro CONFIG+=release || exit /b 1
nmake || exit /b 1
 dir /s /b OpenRGBSPCGearPlugin.dll
