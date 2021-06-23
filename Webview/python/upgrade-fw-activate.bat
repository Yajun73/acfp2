@echo off

echo In batch process, upgrade-fw --activate ....

REM pathfile
echo %1
REM comport
echo %2


REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM activate another image
REM python upgrade-fw.py --activate -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py --activate -p %2

echo Batch (upgrade-fw --activate) is complete .....
