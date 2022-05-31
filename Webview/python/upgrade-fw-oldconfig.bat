@echo off

echo In batch process, upgrade-fw --oldconfig ....

REM pathfile
echo %1
REM comport
echo %2

set PYPATH36=../../../Python36/Python36
set PYPATH38=../../../Python38/Python38
set PYPATH310=../../../Python310/Python310

if exist %PYPATH36% (
    echo use python36 env ...
    set python_path=%PYPATH36%
)

if exist %PYPATH38% (
    echo use python38 env ...
    set python_path=%PYPATH38%
) 

if exist %PYPATH310% (
    echo use python310 env ...
    set python_path=%PYPATH310%
) 


REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM 传旧配置表
REM python upgrade-fw.py --oldconfig old-CONFIG-33.xlsx -p COM19
"%python_path%/python.exe" -u upgrade-fw.py --oldconfig ../../Webview/%1 -p %2

echo Batch (upgrade-fw --oldconfig) is complete .....
