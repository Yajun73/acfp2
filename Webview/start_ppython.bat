@echo off
echo start ppython, ok!

set webview_path=%cd%
echo Webview Path: %webview_path%

cd ..
cd ..

set root=%cd%
set python_path=%cd%\Python36\Python36

rem cd %root%\CFP2-DCO-Chameleon\Webview\python
rem current disk
rem %~d0

cd %webview_path%\python

"%python_path%\python.exe" -u php_python.py

