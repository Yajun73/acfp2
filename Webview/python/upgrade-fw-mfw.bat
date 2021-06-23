@echo off

REM module firmware Binary filename
REM python upgrade-fw.py -b ../../Release/v270/chameleon-merged-fw-v270.bin -p COM19


echo In batch process, module firmware Binary filename ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM  module firmware Binary filename.
"../../../Python36/Python36/python.exe" -u upgrade-fw.py -b ../../Webview/%1 -p %2


echo Batch ( module firmware Binary filename) is complete .....

