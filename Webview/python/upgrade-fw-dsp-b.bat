@echo off

REM dsp firmware Binary filename
REM python upgrade-fw.py -dsp ../../Release/dsp_bin/canopus/flash_image_normal_v1_21_2_0_S.bin --dspimg B -p COM3

echo In batch process, dsp firmware Binary filename ....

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

REM  dsp firmware Binary filename.
"%python_path%/python.exe" -u upgrade-fw.py -dsp ../../Webview/%1 --dspimg B -p %2


echo Batch ( dsp firmware Binary filename) is complete .....
