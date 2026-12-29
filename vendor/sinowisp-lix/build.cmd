@echo off
cd /d "%~dp0"
cargo build --release --locked
if errorlevel 1 exit /b 1
copy /Y target\release\sinowisp.exe sinowisp-lix.exe
