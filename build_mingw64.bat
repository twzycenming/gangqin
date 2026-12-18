@echo off
chcp 65001 >nul
setlocal

rem Use this script folder as project root, no hardcoded drive paths
cd /d "%~dp0"

if exist "D:\msys64\mingw64\bin\g++.exe" set "PATH=D:\msys64\mingw64\bin;%PATH%"

echo ========================================
echo PianoTrainer SDL2 Build
echo ========================================

g++ -std=c++17 -O2 -Wall -Wno-unused-parameter -static-libgcc -static-libstdc++ -mwindows -I"%~dp0include" -I"%~dp0include\SDL2" "%~dp0main.cpp" -L"%~dp0libs" -o "%~dp0PianoTrainer.exe" -lSDL2 -lSDL2_ttf -lSDL2_mixer -lcomdlg32

if errorlevel 1 (
    echo.
    echo Compile failed!
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build OK!
echo %~dp0PianoTrainer.exe
echo ========================================

pause