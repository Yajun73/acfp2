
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
from chameleon.configuration import Configuration
from chameleon.common import downloadConfigFile
from chameleon.ddm import DDM


TEST_RX_POWER = -10

class TEST:
    def __init__(self):
        self.b = Broker()
        self.ConfigTab = CONFIGTAB()
        self.CaliCondition = CALICONDITION()
        self.CaliCase = CALICASE(self.b)
        self.TestCase = TESTCASE(self.b)
        self.cfg = Configuration(self.b)
        self.flash = Flash(self.b)
        self.Common = COMMON(self.b)
        self.Params = PARAMETER()
        self.ModeList = self.Params.CaliModeList()
    
    def TestCase_ModeChange(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b
        ModuleSN = self.Common.ModuleSNGet()    
        
        # C_200G_QPSK_HP
        # C_200G_16QAM_PS
        # C_400G_16QAM_SDFEC
        # C_400G_16QAMps_67G
        # C_400G_16QAMps_69G
        # C_400G_16QAM_ZR_400GE 


        self.CaliFreq = 193.6  

        b.pin_set('MRST',0)
        time.sleep(0.5)
        b.pin_set('MRST',1)
        time.sleep(0.5)              
        b.pin_set('LPW',1)

        RxPowerList = [ [],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20, -22, -24],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20, -22, -24],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20],
                        [0, -3, -6, -10, -12, -14, -16, -18, -20] ]

        TestTempList = [0,45,70]
        TestModeIndex = [1,2,3,4,5,6]

        TestModeIndex = [1,2,3,4,6]
        TestTempList = [0, 70, 45]

        for TempSet in TestTempList:
            
            self.Common.SetModuleFreq(self.CaliFreq)
            time.sleep(1)
            
            for ModeIndex in TestModeIndex:
                SetModeStatus = self.Common.SetTransceiverMode(ModeIndex,self.ModeList[ModeIndex])
                if SetModeStatus == 0:
                    break                
                b.pin_set('LPW',0)
                b.pin_set('TXD',0)
                self.CaliCondition.InstrumentInit(self.CaliFreq, ModeIndex)
                if self.Common.ModuleCheckReg(0xb016,0x20,1,180):
                    print('Module is Ready!')
                else:
                    print('Module is not Ready! Please Check...')
                    break

                [TarPower, RxAgcRef, OSNRInit, BerTH, VGAParms] = self.Params.CaliParamInit(self.ModeList[ModeIndex])
                
                self.Common.ModuleOSNRSet(OSNRInit + 3,0.5)
                self.Common.ModuleRxPowerSet(-10,1)
                time.sleep(10)
                
                Path = "TestData/" + str(TempSet) + '_' + self.ModeList[ModeIndex] + '_' + \
                    ModuleSN + time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))

                
                self.TestCase.RxPower_VS_Ber_Curve(Path, BerTH, TempSet)                
                self.TestCase.OSNR_VS_Ber_VS_RxPower_Curve(Path, OSNRInit, BerTH, RxPowerList[ModeIndex], TempSet)              
                self.TestCase.PowerBalance_VS_Freq(Path, 0.3, ModeIndex, TempSet)
                b.pin_set('LPW',1)
                time.sleep(1)
                self.Common.SetModuleFreq(self.CaliFreq)
                time.sleep(1)

    def aCDM_EvaluationTest(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b
        ModuleSN = self.Common.ModuleSNGet()

        FreqList = [190.675,191.0, 191.5, 192.0, 192.5, 193.0, 193.5,
                    194.0, 194.5, 195.0, 195.5, 196.0, 196.4, 196.675]
        OSNRFreqList = [191.0, 193.5,196.4]
        TestTempList = [70, 45, 0]
        SOACurrentList = [200, 300, 400, 500]

        DriverGainInitList = [list(range(-2,5)), 10]    ##GainIndex, Step
        OSNRInitList = [25, 2.35e-2,-10]                 ##OSNRInit, BerTH, RxPower
        
        for TempSet in TestTempList:
            Path = "TestData/" + str(TempSet) + '_' + 'aCDM_EvaluationTest'+ '_' + \
                    ModuleSN + time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))
            self.TestCase.aCDMSOACurrent_OSNR_Sweep(Path, FreqList, OSNRFreqList, SOACurrentList, DriverGainInitList, OSNRInitList, TempSet)
            
             

    def Test(self):  
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b    

        # self.CaliCondition.InstrumentInit(191.0, 1)  
        RxPowerList = [0, -3, -6, -10, -12, -14, -16, -18, -20]
        # self.TestCase.OSNR_VS_Ber_VS_RxPower_Curve(None, 30, 1e-2, RxPowerList)
        # self.Common.ModuleVCCSet(3.3,0.01)
        # self.CaliCondition.OTFSetFreq(193.6)
        # self.Common.ModuleCaseTempSet(40,2)
        # self.CaliCondition.SetATSTemp(45)
        # print(self.CaliCondition.GetATSTemp())        
        # print(self.TestCase.OSNRToleranceTest(21.5,2.45e-2,-10))
        # print(self.TestCase.OSNRToleranceTest(20.5 + 3,2.45e-2,-10, '1'))
        # print(self.TestCase.TxDriverGainSweep([[-1,0,1],5],[20.5 + 0.5, 2.45e-2,-10]))

        self.TestCase.RxPower_VS_Ber_Curve('80Path', 2.45e-2, None)
        self.TestCase.OSNR_VS_Ber_VS_RxPower_Curve('80Path', 20.8, 2.45e-2, RxPowerList, None)

    def HeaterSweep(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b   
        from chameleon.aout import Aout
        HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                         Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]

        lane = 5
        DacList = [2.08, 2.82, 2.45, 3.30, 2.62, 2.15]
        for i in range(50):
            DacInit = DacList[lane] + i * 0.008 - 0.1
            HeaterDacList[lane].aval = DacInit
            if i == 0:
                time.sleep(5)
            time.sleep(3)
            print(round(DacInit,3), round(self.CaliCondition.ReadTxPower(),3),sep = '\t')
            


        
Test = TEST()

Test.HeaterSweep()
# Test.TestCase_ModeChange()
# Test.Test()
# Test.aCDM_EvaluationTest()