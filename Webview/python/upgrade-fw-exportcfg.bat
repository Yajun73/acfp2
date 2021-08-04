@echo off

rem python upgrade-fw.py --exportcfg demo.xlsx -p COM3
rem 将模块中的配置导出到PC机上, demo.xlsx是指定的文件名, PC上须要安装有MS OFFICE软件

for /f "tokens=2 delims==" %%a in ('wmic OS Get localdatetime /value') do set "dt=%%a"
set "YY=%dt:~2,2%" & set "YYYY=%dt:~0,4%" & set "MM=%dt:~4,2%" & set "DD=%dt:~6,2%"
set "HH=%dt:~8,2%" & set "Min=%dt:~10,2%" & set "Sec=%dt:~12,2%"
set "datestamp=%YYYY%%MM%%DD%" & set "timestamp=%HH%%Min%%Sec%"
set "fullstamp=%YYYY%-%MM%-%DD%_%HH%-%Min%-%Sec%"

echo In batch process, upgrade-fw --exportcfg ....

REM pathfile
echo %1
REM comport
echo %2
REM mod_sn
echo %3


REM project 
rem set root=../../../
rem cd %root%CFP2-DCO-Chameleon/Python/utilities/
cd ../../Python/utilities/


REM Copy image from active to inactive
REM python upgrade-fw.py -c -p COM19
"../../../Python36/Python36/python.exe" -u upgrade-fw.py --exportcfg module-config-%3-%fullstamp%.xlsx -p %2

echo Batch (upgrade-fw --exportcfg) is complete .....
