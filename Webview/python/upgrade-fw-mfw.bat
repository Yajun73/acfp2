@echo off

REM module firmware Binary filename
REM python upgrade-fw.py -b ../../Release/v270/chameleon-merged-fw-v270.bin -p COM19


echo In batch process, module firmware Binary filename ....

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


REM  module firmware Binary filename.
"%python_path%/python.exe" -u upgrade-fw.py -b ../../Webview/%1 -p %2


echo Batch ( module firmware Binary filename) is complete .....

