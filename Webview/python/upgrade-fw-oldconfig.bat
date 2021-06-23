@echo off

echo In batch process, upgrade-fw --oldconfig ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM 传旧配置表
REM python upgrade-fw.py --oldconfig old-CONFIG-33.xlsx -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py --oldconfig ../../Webview/%1 -p %2

echo Batch (upgrade-fw --oldconfig) is complete .....
