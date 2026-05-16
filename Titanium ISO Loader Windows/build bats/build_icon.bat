@echo off
:: Налаштування кодування для нормального тексту
chcp 65001 >nul
set PATH=C:\msys64\ucrt64\bin;%PATH%

echo === Крок 1: Компіляція іконки ===
windres resource.rc -o resource.o

echo === Крок 2: Компіляція програми ===
g++ "Titanium ISO Loader.cpp" resource.o -o "Titanium Patcher.exe" -static -lgdi32 -lcomctl32 -lmsimg32 -mwindows

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo ЗБІРКА УСПІШНА! Файл: Titanium Patcher.exe
    echo ========================================
) else (
    echo.
    echo ########## ПОМИЛКА ЗБІРКИ! ##########
)

pause