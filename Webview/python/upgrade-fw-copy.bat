@echo off

echo In batch process, upgrade-fw --copy ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM Copy image from active to inactive
REM python upgrade-fw.py -c -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py -c -p %2

echo Batch (upgrade-fw --copy) is complete .....
