@echo off

REM DSP Upgrade Procedue
REM 1)、在PC机上安装chameleon GUI软件, cd Python\utilities> 进入脚本目录

REM 2）、执行以下脚本，对dsp firmware code文件进行预处理，生成bin_merge_dsp.bin文件, 
REM python dsp_move.py --merge ../../Release/flash_image_normal_v0_10_0_0_N.bin -p COM19

REM 3)、执行以下脚本, 将预处理好的文件download到HOST的flash中, 时间8分钟(480s)
REM python dsp_move.py --tohost -p COM19
REM （说明：以上2步不是每次都要执行）

REM 4)、执行以下脚本, 将HOST中的dsp 搬到module中, 时间约30分钟(1671s)
REM python dsp_move.py -d –v -p COM19

echo In batch process, dsp merge and download to host ....

REM pathfile
echo %1
REM comport
echo %2

REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/

REM  执行以下脚本，对dsp firmware code文件进行预处理，生成bin_merge_dsp.bin文件, 
"../../../Python36/Python36/python.exe" -u dsp_move.py --merge ../../Webview/%1 -p %2 -dr %3


REM 执行以下脚本, 将预处理好的文件download到HOST的flash中, 时间8分钟(480s)
"../../../Python36/Python36/python.exe" -u dsp_move.py --tohost -p %2


echo Batch (merge + downlaod) is complete .....

