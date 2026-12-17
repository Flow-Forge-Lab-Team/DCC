@echo off
rem Fetch, build and open the latest main. Double-click to play.
setlocal
title Undercast
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\try.ps1" main %*
set "CODE=%ERRORLEVEL%"
if not "%CODE%"=="0" (
    echo.
    echo Undercast did not start. The error is above.
    pause
)
exit /b %CODE%
