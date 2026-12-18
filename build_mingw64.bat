@echo off
chcp 65001 >nul

cd /d D:\gangqin

set "PATH=D:\msys64\mingw64\bin;%PATH%"

echo ========================================
echo PianoTrainer SDL2 Build
echo ========================================

g++ -std=c++17 -O2 -Wall -Wno-unused-parameter -static-libgcc -static-libstdc++ -mwindows -I"D:\gangqin\include" -I"D:\gangqin\include\SDL2" "main.cpp" -L"D:\gangqin\libs" -o "PianoTrainer.exe" -lSDL2 -lSDL2_ttf -lSDL2_mixer -lcomdlg32

if errorlevel 1 (
    echo.
    echo Compile failed!
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build OK!
echo D:\gangqin\PianoTrainer.exe
echo ========================================

pause