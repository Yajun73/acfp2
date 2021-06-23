@echo off

echo In batch process, upgrade-fw -nvr ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM 传nvr
REM python upgrade-fw.py -nvr new-NVR-chameleon-default.xlsx -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py -nvr ../../Webview/%1 -p %2

echo Batch (upgrade-fw -nvr) is complete .....

