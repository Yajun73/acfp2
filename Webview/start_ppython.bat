@echo off
echo start ppython, ok!

set webview_path=%cd%
echo Webview Path: %webview_path%

cd ..
cd ..

set root=%cd%

set PYPATH36=%cd%\Python36\Python36
set PYPATH38=%cd%\Python38\Python38
set PYPATH310=%cd%\Python310\Python310

if exist %PYPATH36% (
    echo use python36 env ...
    set python_path=%cd%\Python36\Python36
)

if exist %PYPATH38% (
    echo use python38 env ...
    set python_path=%cd%\Python38\Python38
) 

if exist %PYPATH310% (
    echo use python310 env ...
    set python_path=%cd%\Python310\Python310
) 
rem cd %root%\CFP2-DCO-Chameleon\Webview\python
rem current disk
rem %~d0

cd %webview_path%\python

"%python_path%\python.exe" -u php_python.py

