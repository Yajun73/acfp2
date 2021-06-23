@echo off

echo In batch process, run npsbf.py  ....

REM cmd string 
rem echo %1
echo %*

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/

REM Merge files!!
rem #PACKAGE SCRIPT
rem npsbf.py 
rem ##模块 FW（两个同时出现）
rem -m ../../Release/20a05/chameleon-main-20a05.bin 
rem -s ../../Release/20a05/chameleon-slave-20a05.bin
rem ##DSP FW
rem -d ../../Release/dsp_test.bin -dr 0x000b0300
rem ##配置文件
rem --cfg config-template-dual-33.xlsx --sn A1020600233 
rem #输出文件的命名规则
rem -b ../../Release/20a05/MERGE_20a05_w_dsp_test.bin -w 

rem #VERIFY
rem -v


rem "../../../Python36/Python36/python.exe" -u npsbf.py %1 

"../../../Python36/Python36/python.exe" -u npsbf_for_gui.py %*

echo copying the package file to web root ...


COPY /Y .\MERGE*.BIN ..\..\Webview\php\

echo Batch (npsbf.py) is complete .....

