@echo off

echo In batch process, upgrade-fw --clearcfg ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM 清掉新配置表, Clear new config talbe
REM python upgrade-fw.py --clearcfg -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py --clearcfg -p %2


echo Batch (upgrade-fw --clearcfg) is complete .....
