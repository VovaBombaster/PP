@echo off
echo Запуск двух экземпляров

if exist balance.txt del balance.txt

start "Instance 1" /D "." lw5.exe

start "Instance 2" /D "." lw5.exe

echo.

pause