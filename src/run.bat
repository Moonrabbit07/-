@echo off
chcp 65001 >nul
cd /d "%~dp0"

if not exist postal.exe (
  echo postal.exe not found. Run build.bat first.
  pause
  exit /b 1
)

if "%~1"=="" (
  postal.exe tests\original.txt
) else (
  postal.exe %*
)
echo.
pause
