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


REM Copy image from active to inactive
REM python upgrade-fw.py -c -p COM19
rem "%python_path%/python.exe" -u upgrade-fw.py --exportcfg module-config-%3-%fullstamp%.xlsx -p %2

"%python_path%/python.exe" -u upgrade-fw.py --exportcfg cfg.xlsx -p %2


echo Batch (upgrade-fw --exportcfg) is complete .....
