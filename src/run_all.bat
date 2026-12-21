@echo off
chcp 65001 >nul
rem Go to the folder of this bat file first.
cd /d "%~dp0"

if not exist main.c (
  echo [ERROR] main.c not found in the current folder.
  echo         Current folder: %CD%
  echo.
  echo You are probably running this bat directly inside a zip archive.
  echo Please extract the WHOLE zip to a normal folder first,
  echo then open the extracted folder and run run_all.bat again.
  echo.
  pause
  exit /b 1
)

echo ============================================================
echo 1/3  Build
echo ============================================================
where gcc >nul 2>nul
if errorlevel 1 (
  echo [ERROR] gcc not found in PATH.
  echo         Install MinGW-w64, add its bin folder to PATH, then reopen cmd.
  pause
  exit /b 1
)
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 main.c graph.c shortest_path.c matching.c euler.c verify.c -o postal.exe
if errorlevel 1 goto fail
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -D__USE_MINGW_ANSI_STDIO=1 verify_selftest.c graph.c shortest_path.c matching.c euler.c verify.c -o selftest.exe
if errorlevel 1 goto fail

echo.
echo ============================================================
echo 2/3  Integration regression tests (12 cases)
echo ============================================================
set "PYTHONIOENCODING=utf-8"
rem The python.exe in WindowsApps is a Store stub that does nothing,
rem so probe by actually running it instead of just looking for the name.
set "PY="
call :probe python
if not defined PY call :probe py -3
if not defined PY call :probe python3

if defined PY (
  echo Using: %PY%
  %PY% -X utf8 run_tests.py --no-build
  if errorlevel 1 goto fail
) else (
  echo [ERROR] No working Python 3 found. 12 integration regression tests CANNOT run.
  echo         Please install Python 3, or enable the py -3 launcher, then rerun.
  echo         A complete final acceptance cannot skip these tests.
  goto fail
)

echo.
echo ============================================================
echo 3/3  M5 verifier negative tests (10 cases)
echo ============================================================
selftest.exe
if errorlevel 1 goto fail

echo.
echo ALL DONE. Check the summaries above.
pause
exit /b 0

:fail
echo.
echo SOMETHING FAILED, please check the output above.
pause
exit /b 1

:probe
if defined PY goto :eof
%* -c "import sys" >nul 2>nul
if errorlevel 1 goto :eof
set "PY=%*"
goto :eof
