@echo off

REM dsp firmware Binary filename
REM python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/canopus_image_normal_v1_14_2_0_N.bin -p COM3

echo In batch process, dsp firmware Binary filename ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/

REM  dsp firmware Binary filename.
"../../../Python36/Python36/python.exe" -u upgrade-fw.py -dsp ../../Webview/%1 -p %2

echo Batch ( dsp firmware Binary filename) is complete .....
