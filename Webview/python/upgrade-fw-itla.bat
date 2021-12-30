@echo off

REM itla firmware Binary filename
REM python upgrade-fw.py --itla ../../Release/itla_fw/ECL_nITLA_V10.03-2.ray -p COM3

echo In batch process, itla firmware Binary filename ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM  itla firmware Binary filename.
"../../../Python36/Python36/python.exe" -u upgrade-fw.py --itla ../../Webview/%1 -p %2


echo Batch ( itla firmware Binary filename) is complete .....
