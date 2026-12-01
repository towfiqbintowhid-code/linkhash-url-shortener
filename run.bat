@echo off
REM Double-click this file. It compiles main.c in this same folder and runs the program.
cd /d "%~dp0"
echo Compiling main.c ...
gcc -std=c11 -D__USE_MINGW_ANSI_STDIO=1 -o linkhash main.c
if errorlevel 1 (
  echo.
  echo Compile failed. Is gcc installed? Try Code::Blocks or onlinegdb.com instead.
  pause
  exit /b
)
echo Done. Starting the program...
echo.
linkhash.exe
echo.
pause
