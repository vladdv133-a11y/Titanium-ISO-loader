@echo off
chcp 65001 >nul
set PATH=C:\msys64\ucrt64\bin;%PATH%

echo === Крок 1: Спроба компіляції ресурсів ===
windres resource.rc -o resource.o 2>nul

echo === Крок 2: Статичний білд ===
:: Якщо resource.o не створився, компілюємо без нього
if exist resource.o (
    g++ "Titanium ISO Loader.cpp" resource.o -o "Titanium Patcher.exe" -static -static-libgcc -static-libstdc++ -lgdi32 -lcomctl32 -lmsimg32 -mwindows
) else (
    g++ "Titanium ISO Loader.cpp" -o "Titanium Patcher.exe" -static -static-libgcc -static-libstdc++ -lgdi32 -lcomctl32 -lmsimg32 -mwindows
)

if %ERRORLEVEL% EQU 0 (
    echo Успіх! Програму створено.
) else (
    echo Все одно помилка. Перевір назву .cpp файлу!
)
pause