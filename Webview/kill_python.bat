@echo off

REM TO KILL PYTHON PROCESS （ON PORT 21230）
for /f "tokens=5" %%a in ('netstat -aon ^| find "21230"') do taskkill /f /pid %%a