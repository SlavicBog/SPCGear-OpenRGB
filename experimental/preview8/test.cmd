@echo off
setlocal
cd /d "%~dp0"
if not exist OpenRGB-master\RGBController\RGBControllerInterface.h (echo Extract matching OpenRGB-master source first.& exit /b 1)
where cl.exe >nul 2>nul || (echo Run from VS 2022 x64 Native Tools Command Prompt.& exit /b 1)
set "TESTOUT=%TEMP%\SPCGear-p8-tests-%RANDOM%-%RANDOM%"
mkdir "%TESTOUT%" || exit /b 1
for %%F in (test_*.cpp) do (
  cl /nologo /std:c++17 /EHsc /O2 /I"OpenRGB-master\RGBController" /I"OpenRGB-master\dependencies\json" "%%F" /Fo"%TESTOUT%\%%~nF.obj" /Fe"%TESTOUT%\%%~nF.exe" || exit /b 1
  "%TESTOUT%\%%~nF.exe" || exit /b 1
)
rmdir /s /q "%TESTOUT%"
echo All portable tests passed.
