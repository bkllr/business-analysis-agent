@echo off
chcp 65001 >nul 2>&1
title 经营分析智能体 - 启动器

echo ============================================
echo    经营分析智能体 - 一键启动/重启
echo ============================================
echo.

set "PROJECT=C:\Users\llr\Documents\QT\BusinessAnalysisAgent"
set "QT_TOOLS=C:\Qt\Tools\mingw1310_64\bin"
set "QT_LIBS=C:\Qt\6.11.1\mingw_64\bin"

:: ---- 停止所有相关进程 ----
echo [1/5] 停止现有进程...
taskkill /f /im "BusinessAnalysisAgent.exe" >nul 2>&1
for /f "tokens=5" %%p in ('netstat -aon 2^>nul ^| findstr ":8000.*LISTENING"') do (
    taskkill /f /pid %%p >nul 2>&1
)
timeout /t 2 /nobreak >nul
echo       已停止

:: ---- 启动后端 ----
echo [2/5] 启动后端 (FastAPI :8000)...
cd /d "%PROJECT%\server"
start "BAA-Server" /min cmd /c "python -m uvicorn app.main:app --host 0.0.0.0 --port 8000 --reload --reload-dir app"
echo       后端已启动

:: ---- 设置构建环境 ----
echo [3/5] 设置构建环境...
set "PATH=%QT_TOOLS%;%QT_LIBS%;%PATH%"

:: ---- 构建前端 ----
echo [4/5] 构建前端 (mingw32-make)...
cd /d "%PROJECT%\build"
del /f app\release\main.o >nul 2>&1
del /f ui\release\*.o  >nul 2>&1
mingw32-make -j4 >build.log 2>&1
if errorlevel 1 (
    echo       [错误] 构建失败！请查看 build\build.log
    echo.
    type build.log
    echo.
    pause
    exit /b 1
)
echo       构建成功

:: ---- 部署并启动前端 ----
echo [5/5] 部署并启动客户端...
windeployqt6 --no-translations app\release\BusinessAnalysisAgent.exe >nul 2>&1
start "" "app\release\BusinessAnalysisAgent.exe"

echo.
echo ============================================
echo    启动完成！
echo    后端: http://localhost:8000
echo    前端: build\app\release\BusinessAnalysisAgent.exe
echo ============================================
echo.
pause
