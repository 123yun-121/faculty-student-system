@echo off
setlocal

if not exist "data\sample\users.txt" (
    echo 缺少 data\sample\users.txt，无法初始化。
    pause
    exit /b 1
)

copy /Y "data\sample\*.txt" "data\" >nul
echo 已初始化 data\。
echo 演示账号：admin/admin123、T001/teacher123、S001/student123
pause
