@echo off

echo start webserver, ok!
echo click 'Start GUI' to launch GUI.

set webview_path=%cd%
echo Webview Path: %webview_path%

cd ..
cd ..

set root=%cd%
set php_path=%cd%\php

rem echo %root%
rem echo %php_path%
rem "%php_path%\php.exe" -S 127.0.0.1:8888 -t "%root%\CFP2-DCO-Chameleon\Webview\php"

"%php_path%\php.exe" -S 0.0.0.0:8888 -t "%webview_path%\php"
