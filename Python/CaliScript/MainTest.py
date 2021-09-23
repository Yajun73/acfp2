
import sys
sys.path.append('..')
import time

import numpy as np
from CaliCase import CALICASE
from ConfigTab import CONFIGTAB
from CaliCondition import CALICONDITION
from Common import COMMON
from Parameter import PARAMETER
from TestCase import TESTCASE


from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.configuration_new import ConfigurationNew
from chameleon.common import downloadNewConfigFile
from chameleon.ddm import DDM


TEST_RX_POWER = -10

class TEST:
    def __init__(self):
        self.b = Broker()
        self.ConfigTab = CONFIGTAB()
        self.CaliCondition = CALICONDITION()
        self.CaliCase = CALICASE(self.b)
        self.TestCase = TESTCASE(self.b)
        self.cfg = ConfigurationNew(self.b)
        self.flash = Flash(self.b)
        self.Common = COMMON(self.b)
        self.Params = PARAMETER()
        
        [self.ModeList,self.CaliDataDict,self.CaliItemName] = self.ConfigTab.CaliDataDemoGet('aCFP2_Demo_ConfigTab_Inphi.xlsx')
        self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
        self.CaliModeIndex = None
        self.CaliMode = None
        self.DefaultSignalType = None
        self.DefaultLineMapping = None
        self.DrvVendor = None
        self.GcLimit = self.Params.RxGcLimit()

    def DataRecordName(self, Path, DataName):
        NameTemp = ['TimeRecord'] + DataName
        Name = '''
        0Cycle
        1caseTemp
        2TxPower    
        3RxPower
        4TxPower_X
        5TxPower_Y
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

    def DataRecord(self, Path,Cycle,DataName,Data):
        ddm = DDM(self.b)
        TimeRecord = time.time()
        DataFile = open(Path + ".csv",'a')
        RecordData = {}

        RecordData['TimeNow'] = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
        for i in range(len(DataName)):
            RecordData[DataName[i]] = Data[i]

        RecordData['0'] = Cycle
        RecordData['1'] = ddm.case_temp
        RecordData['2'] = ddm.tx_power
        RecordData['3'] = ddm.rx_power
        self.CaliCase.Tx_Mute([1,1,0,0])
        time.sleep(1)
        RecordData['4'] = ddm.tx_power
        self.CaliCase.Tx_Mute([0,0,1,1])
        time.sleep(1)
        RecordData['5'] = ddm.tx_power
        self.CaliCase.Tx_Mute([0,0,0,0])
        time.sleep(1)

        
            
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
        # HighTempPro(RecordData['4'])
        return RecordData               

    def CdmPower_FreqSweep(self, Path):
        b = self.b
        DataName = ['Freq','ABCTime','APCTime','DspLockedTime']
        self.DataRecordName(Path, DataName)

        FreqList = np.arange(190.675,196.68,0.075)

        for FreqSet in FreqList:
            b.mdio_write(0xb410,-1000)
            self.Common.SetModuleFreq(FreqSet)
            time.sleep(2)
            ABCTime = self.Common.CheckABCReady(100) + 2
            APCTime = self.Common.CheckAPCReady(100)
            LockedTime = self.Common.ModuleCheckReg(0x9007, 0xFF, 0.1, 60)
            if LockedTime != 0:
                print('Change Freq %3.5f Success! time: %2.2f'%(FreqSet,ABCTime)) 
            else:
                print('Change Freq %3.5f Fail!'%(FreqSet))
                return 0
                break

            Data = [FreqSet,ABCTime,APCTime,LockedTime]
            TimeStart = time.time()
            b.mdio_write(0xb410,1000)
            time.sleep(5)
            for j in range(1):
                if (time.time() - TimeStart) > 10:
                    break
                RecordData = self.DataRecord(Path,j,DataName,Data)
        return 1

    def ModeChangeTest(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b

        ModuleSN = self.Common.ModuleSNGet()

        CaliModeIndex = [1,2,3,4,6]

        b.pin_set('LPW',1)
        time.sleep(1)
        for ModeIndex in CaliModeIndex:
                SetModeStatus = self.Common.SetTransceiverMode(ModeIndex,self.ModeList[ModeIndex])
                if SetModeStatus == 0:
                    break
                
                b.pin_set('LPW',0)
                b.pin_set('TXD',0)
                if self.Common.ModuleCheckReg(0xb016,0x20,1,180):
                    print('Module is Ready!')
                else:
                    print('Module is not Ready! Please Check...')
                    break

                TestCase = "FreqSwitch"
                Path = "logs/" + TestCase + '_' + self.ModeList[ModeIndex] + '_' + ModuleSN + time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))
                if (self.CdmPower_FreqSweep(Path) == 0):
                    break
                b.pin_set('LPW',1)
                time.sleep(1)
      
Test = TEST()
Test.ModeChangeTest()
