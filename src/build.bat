@echo off
chcp 65001 >nul
rem Go to the folder of this bat file first, otherwise gcc cannot
rem find the source files when started from C:\Windows\System32.
cd /d "%~dp0"

echo === Build postal.exe (M1-M5) ===
echo Working dir: %CD%
echo.

rem If this bat is started directly from inside a zip preview, only this
rem bat exists in a temp folder and all the .c files are missing.
if not exist main.c (
  echo [ERROR] main.c not found in the current folder.
  echo         Current folder: %CD%
  echo.
  echo You are probably running this bat directly inside a zip archive.
  echo Please extract the WHOLE zip to a normal folder first,
  echo then open the extracted folder and run build.bat again.
  echo.
  pause
  exit /b 1
)

where gcc >nul 2>nul
if errorlevel 1 (
  echo [ERROR] gcc not found in PATH.
  echo         Install MinGW-w64, add its bin folder to PATH, then reopen cmd.
  echo.
  pause
  exit /b 1
)

echo === Build main program ===
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 main.c graph.c shortest_path.c matching.c euler.c verify.c -o postal.exe
if errorlevel 1 goto fail

echo.
echo === Build M5 verifier self-test ===
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 verify_selftest.c graph.c shortest_path.c matching.c euler.c verify.c -o selftest.exe
if errorlevel 1 goto fail

echo.
echo OK: postal.exe and selftest.exe are ready.
echo Next: double-click run.bat, or run postal.exe tests\original.txt
pause
exit /b 0

:fail
echo.
echo BUILD FAILED.
pause
exit /b 1
