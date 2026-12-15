@echo off
setlocal
cd /d "%~dp0"
chcp 65001 >nul
set "PATH=C:\TDM-GCC-64\bin;%PATH%"
echo Building SVG...
g++ -std=c++17 -Wall -Wextra -pedantic -g main.cpp -o svg_lab.exe
if errorlevel 1 goto failed
.\svg_lab.exe
if not errorlevel 1 exit /b 0
:failed
pause
exit /b 1
