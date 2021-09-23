import sys
sys.path.append('..')

import unittest
import time
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
import struct
import random
import xlrd
import ctypes

from chameleon.configuration import Configuration
from chameleon.configurationOld import ConfigurationOld
from chameleon.config import Config
from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC
from chameleon.cdm import CDM
from chameleon.ddm import DDM
from chameleon.apc import APC
from chameleon.ltc import LTC
from chameleon.dpin import DPin
from chameleon.itla import ITLA
from chameleon.log import Log
from chameleon.common import dumpHex
from chameleon.crc32 import CRC32, DEFAULT_CRC32_INIT_VALUE, CRC32_file, CRC32_old, DEFAULT_CRC32_INIT_VALUE_OLD
from chameleon.upgrade import Upgrade
from chameleon.version import Version
from chameleon.flash import Flash
from chameleon.common import downloadConfigFile 


from CaliCase import CALICASE
from ConfigTab import CONFIGTAB
from CaliCondition import CALICONDITION
from Common import COMMON
from Parameter import PARAMETER
    

b = Broker()
Port = input("inpurt port:")
b.port = 'COM' + Port
dsp = Canopus(b)
ca = CanopusApi(dsp)
ddm = DDM(b)


ConfigTab = CONFIGTAB()
CaliCondition = CALICONDITION()
CaliCase = CALICASE(b)
flash = Flash(b)
Common = COMMON(b)
Params = PARAMETER()


b1 = Broker()
##Port = input("Cross link port:")
##b1.port = 'COM' + Port
    
def GetModuleSN():
    SNList = ''
    for i in range(16):
        RegVal = b.mdio_read(0x8044 + i)
        if RegVal == 0 or RegVal == 32:
            break
        SNList = SNList + chr(RegVal)
    return SNList

def GetModuleMaxChan():
    FreqStart = (b.mdio_read(0x818A)<<8) + b.mdio_read(0x818B) + \
                ((b.mdio_read(0x818C)<<8) + b.mdio_read(0x818D))/20000
    FreqEnd = (b.mdio_read(0x818E)<<8) + b.mdio_read(0x818F) + \
                ((b.mdio_read(0x8190)<<8) + b.mdio_read(0x8191))/20000
    MaxChan = int((FreqEnd - FreqStart)/0.00625) + 1
    return [FreqStart,MaxChan]

def HighTempPro(CaseTemp):
    if CaseTemp > 85:
        b.MOD_RSTn = 0
        b.btn_set_cfpwroff(1)

def CheckABCReady(Timeout):
    i = 0
    TimeStart = time.time()
    time.sleep(0.1)
    while (i == 0):
        TimeEnd = time.time() -TimeStart
        if (b.mdio_read(0x9008) >> 4 & 1) :
            i = 1
            break
        else:
            time.sleep(0.1)
        if TimeEnd > Timeout:
            i = 1
            TimeEnd = 0
    return TimeEnd

def CheckAPCReady(Timeout):
    i = 0
    TimeStart = time.time()
    time.sleep(0.1)
    while (i == 0):
        TimeEnd = time.time()-TimeStart
        if (b.mdio_read(0x9008) >> 5 & 1) :
            i = 1
            break
        else:
            time.sleep(0.1)
        if TimeEnd > Timeout:
            i = 1
            TimeEnd = 0
    return TimeEnd

def CheckRegVal(Reg,TarVal,Timeout):
    i = 0
    TimeStart = time.time()
    time.sleep(0.1)
    while (i == 0):
        TimeEnd = time.time()-TimeStart
        if b.mdio_read(Reg) == TarVal :
            break
        else:
            time.sleep(0.1)
        if TimeEnd > Timeout:
            i = 1
            TimeEnd = 0
    return TimeEnd

def CheckModuleReady(Timeout):
    flag = 0
    Start = time.time()
    for i in range(Timeout):
        if b.mdio_read(0xb016) == 0x20 :
            flag = 1
            break
        elif b.mdio_read(0xb016) == 0x40 :
            flag = -1
            break
        else:
            time.sleep(1)
    
    return [flag,time.time() - Start]



def DataRecordName(Path,DataName):
    NameTemp = ['TimeRecord'] + DataName
    Name = '''
    0Cycle
    1caseTemp
    2TxPower    
    3Network0_FEC_ucb
    4Network1_FEC_ucb
    5Network2_FEC_ucb
    6Network3_FEC_ucb
    7Network0_FEC_bit
    8Network1_FEC_bit
    9Network2_FEC_bit
    10Network3_FEC_bit
    11Network0_FEC_Ber
    12Network1_FEC_ber
    13Network2_FEC_ber
    14Network3_FEC_ber
    CDMPower
    '''.split()
    Name = NameTemp + Name 
    DataFile = open(Path + ".csv",'a')
    for i in range(len(Name)):
        DataFile.write("{},".format(Name[i]))
        DataFile.flush()

    DataFile.write("\n")
    DataFile.flush()
    DataFile.close()
    return DataName

def DataRecord(Path,Cycle,DataName,Data):
    TimeRecord = time.time()
    DataFile = open(Path + ".csv",'a')
    RecordData = {}

    RecordData['TimeNow'] = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    for i in range(len(DataName)):
        RecordData[DataName[i]] = Data[i]

    bit_count = []
    ucb = []
    ber = []
    for framer in range(4):
        ErrorStatistics = ca.GetErrorCorrectionStatistics(framer,1)        
        bit_count.append(ErrorStatistics['accum_bit_count'])
        ber.append(ErrorStatistics['accum_corrected_error_count']/ErrorStatistics['accum_bit_count'])
        ucb.append(ErrorStatistics['accum_uncorrected_codeword_count'])


    RecordData['0'] = Cycle
    RecordData['1'] = ddm.case_temp
    RecordData['2'] = ddm.tx_power
    RecordData['3'] = ucb[0]
    RecordData['4'] = ucb[1]
    RecordData['5'] = ucb[2]
    RecordData['6'] = ucb[3]
    RecordData['7'] = bit_count[0]
    RecordData['8'] = bit_count[1]
    RecordData['9'] = bit_count[2]
    RecordData['10'] = bit_count[3]
    RecordData['11'] = ber[0]
    RecordData['12'] = ber[1]
    RecordData['13'] = ber[2]
    RecordData['14'] = ber[3]
    RecordData['15'] = CaliCondition.ReadTxPower()
    
        
    for i in range(len(RecordData)):
        if i == 0 :
            DataFile.write("{},".format(RecordData['TimeNow']))
            DataFile.flush()
        elif i < (len(DataName) + 1) and i > 0:
            DataFile.write("{},".format(RecordData[DataName[i-1]]))
            DataFile.flush()
        else:
            DataFile.write("{},".format(RecordData[str(i - len(DataName) - 1)]))
            DataFile.flush()
            
    DataFile.write("\n")
    DataFile.flush()
    DataFile.close()

    
    while True:
        if time.time() - TimeRecord > 0.8 :
            break
        else:
            time.sleep(0.25)
    HighTempPro(RecordData['4'])
    return RecordData


def Test_ResetOnly(times):
    SuccessCount = 0
    FailCount = 0    
    for i in range(times):
        b.MOD_RSTn = 0
        time.sleep(1)
        b.MOD_RSTn = 1
        time.sleep(1)
        ReadyTime = CheckRegVal(0xb016,0x20,240)
        if ReadyTime >= 240 or ReadyTime == 0:
            FailCount += 1
            print('Reset cycle is %d, FailCout: %d:'%(i,FailCount))
            break
        else:
            print('Reset cycle is %d, Success, time %d:'%(i,ReadyTime))
    return FailCount

def Test_LowPowerOnly(times):
    FailCount = 0
    b.MOD_RSTn = 0
    time.sleep(1)
    b.MOD_RSTn = 1    
    for i in range(times):
        b.MOD_LOPWR = 1
        time.sleep(1)
        b.MOD_LOPWR = 0
        time.sleep(1)
        [flag,ReadyTime] = CheckModuleReady(240)

        if flag == 0 or flag == -1:
            FailCount += 1
            print('Reset cycle is %d, FailCout: %d:'%(i,FailCount))
            break
        else:
            print('Reset cycle is %d, Success, time %d:'%(i,ReadyTime))
    return FailCount



def Test_FreqChange(Path,Times):
    DataName = ['Freq','ABCTime','APCTime','DspLockedTime']
    DataRecordName(Path,DataName)
    [FreqInit,MaxChan] = GetModuleMaxChan()
    ChanInit = b.mdio_read(0xb400)&0x3FF
    Grid = 0xA000

    b.disable_pm(1)
    for i in range(Times):
        ChanSet = random.randint(1, MaxChan)
        while ( ChanSet != ChanInit):
            ChanInit = ChanSet
            FreqRegVal = Grid + ChanSet
            FreqSet = FreqInit + (ChanSet-1) * 0.00625
            CaliCondition.OTFInit(FreqSet,1)
            print('Change Freq: %3.5f'%FreqSet)
            b.mdio_write(0xb410,-400)
            b.mdio_write(0xb400,FreqRegVal)
            time.sleep(2)
            ABCTime = CheckABCReady(100) + 2
            APCTime = CheckAPCReady(100)
            LockedTime = CheckRegVal(0x9007,0xFF,60)
            
            ca.TriggerMonitors()
            time.sleep(0.5)
            if LockedTime != 0:
                print('Change Freq %3.5f Success! time: %2.2f'%(FreqSet,ABCTime))              
            else:
                print('Change Freq %3.5f Fail!'%(FreqSet))

            Data = [FreqSet,ABCTime,APCTime,LockedTime]
            b.mdio_write(0xb410,1000)
            TimeStart = time.time()
            for j in range(30):
                if (time.time() - TimeStart) > 30:
                    break
                ca.TriggerMonitors()
                time.sleep(0.5)
                RecordData = DataRecord(Path,j,DataName,Data)
     

def Run():
    ModuleSN = GetModuleSN()
    print('ModuleSN:',ModuleSN)

    [ModeList,CaliDataDict,CaliItemName] = ConfigTab.CaliDataDemoGet('aCFP2_Demo_ConfigTab_Inphi.xlsx')

    print(ModeList)
    CaliModeIndex = [1,2,3,4,6]
    ModeIndex = 4
    SetModeStatus = Common.SetTransceiverMode(ModeIndex,ModeList[ModeIndex])
    b.pin_set('LPW',1)
    for ModeIndex in CaliModeIndex:
            SetModeStatus = Common.SetTransceiverMode(ModeIndex,ModeList[ModeIndex])
            if SetModeStatus == 0:
                break
            
            b.pin_set('LPW',0)
            b.pin_set('TXD',0)
            if Common.ModuleCheckReg(0xb016,0x20,1,180):
                print('Module is Ready!')
            else:
                print('Module is not Ready! Please Check...')
                break

            # self.CaliCondition.InstrumentInit(self.CaliFreq,ModeIndex)

            TestCase = "FreqSwitch"
            Path = "logs/" + TestCase + '_' + '_' + ModeList[ModeIndex] + ModuleSN + time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))
            Test_FreqChange(Path,400)
            b.pin_set('LPW',1)
            time.sleep(1)


Run()

# Test_LowPowerOnly(10000)

##print(CheckModuleReady(240))

    