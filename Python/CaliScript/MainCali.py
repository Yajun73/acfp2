
import sys
sys.path.append('..')
import time

from CaliCase import CALICASE
from ConfigTab import CONFIGTAB
from CaliCondition import CALICONDITION
from Common import COMMON
from Parameter import PARAMETER


from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.configuration_new import ConfigurationNew
from chameleon.common import downloadNewConfigFile


TEST_RX_POWER = -10

class Calibration:
    def __init__(self,CaliFreq):
        self.b = Broker()
        self.ConfigTab = CONFIGTAB()
        self.CaliCondition = CALICONDITION()
        self.CaliCase = CALICASE(self.b)
        self.cfg = ConfigurationNew(self.b)
        self.flash = Flash(self.b)
        self.Common = COMMON(self.b)
        self.Params = PARAMETER()
        
        self.CaliFreq = CaliFreq
        [self.ModeList,self.CaliDataDict,self.CaliItemName] = self.ConfigTab.CaliDataDemoGet('aCFP2_Demo_ConfigTab_Inphi.xlsx')
        self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
        self.CaliModeIndex = None
        self.CaliMode = None
        self.DefaultSignalType = None
        self.DefaultLineMapping = None
        self.DrvVendor = None
        self.GcLimit = self.Params.RxGcLimit()

    def CaliInit(self):   
        [ModeList,CaliDataDict,CaliItemName] = [self.ModeList,self.CaliDataDict,self.CaliItemName]
        
        CaliModeIndex = []
        CaliMode = []
        for Index in range(len(ModeList)):
            if 0 == Index:
                continue
            j = 0
            while(j < 50):
                IndexTmp = input(ModeList[Index] + ":\t\t" + "DspMode if need Calibration: y/n \t")
                if IndexTmp == "y":
                    CaliModeIndex.append(Index)
                    CaliMode.append(ModeList[Index])
                    break
                elif IndexTmp == "n":
                    break
                else:
                    print("please input 'y' or 'n'")
                    j = j + 1

        SignalTypeNameList = ["100GE","400GE","OTL","FlexO"]
        SignalTypList = [5,6,1,2]
        print("SignalTypeList:\n0:100GE\n1:400GE\n2:OTL\n3:FlexO")
        j = 0
        while(j < 50):
            IndexTmp = int(input("Default signal type index: \t"))
            if 0 <= IndexTmp <= 3:
                DefaultSignalType = SignalTypList[IndexTmp]
                break
            else:
                print("please input 0 to 3 \t")
                j = j + 1

        self.CaliModeIndex = CaliModeIndex
        self.CaliMode = CaliMode
        self.DefaultSignalType = DefaultSignalType
        self.DefaultLineMapping = self.Params.ModeSignalTypeAndLineMaping(DefaultSignalType)
        
    def CaliConfigTabUpdate(self,ConfPath):
        b = self.b
        ConfFile = ConfPath + ".xlsx"
        b.pin_set('MRST',0)
        time.sleep(0.5)
        b.pin_set('MRST',1)
        time.sleep(0.5)
        b.pin_set('LPW',1)
        time.sleep(1)
        
        self.cfg.export(ConfFile)        
        self.ConfigTab.CaliDataInit(ConfPath, self.CaliMode, self.DrvVendor)

        [self.ModeList,self.CaliDataDict,self.CaliItemName] = self.ConfigTab.CaliDataDemoGet(ConfFile) 

        for Mode in self.ModeList:
            if Mode == 'C_400G_16QAM_ZR_400GE' or Mode == 'C_400G_16QAM_ZR_4x100GE' or Mode == 'Common':
                continue
            for i in range(4):
                if self.CaliDataDict[Mode][self.CaliItemName[22]][0][i] != 0:
                    self.CaliDataDict[Mode][self.CaliItemName[22]][0][i] = self.DefaultSignalType 
                    self.CaliDataDict[Mode][self.CaliItemName[22]][1][i] = self.DefaultLineMapping

        downloadNewConfigFile(self.flash, ConfFile)
        
        b.pin_set('MRST',0)
        time.sleep(0.5)
        b.pin_set('MRST',1)
        time.sleep(0.5)
        b.pin_set('LPW',1)
        time.sleep(1)
    
    # def CaliDataCopy(self, Modelist, )

    def PowerCali(self, DataPath):
        VOASetList = self.CaliDataDict[self.ModeList[0]][self.CaliItemName[4]][0]
        TxPowerCoeff = self.CaliCase.Tx_PowerFit(DataPath, VOASetList)
        RxPowerCoeff = self.CaliCase.Rx_PowerFit(DataPath)
        
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[2]] = TxPowerCoeff[0]     ##TxPD [k,b]
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[4]][1] = TxPowerCoeff[1]  ##[VOA_ATT_list]
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[3]] = RxPowerCoeff        ##RxPD [k,b]
        
    def CaliRun(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b  
        TimeStart = time.time()
        ModuleSN = self.Common.ModuleSNGet()
        self.DrvVendor = self.Common.ModuleDriverVendorGet()

        self.CaliInit()
        if self.CaliModeIndex == None:
            return 0      
        
        TimeIndex = time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))
        ConfPath = "ConfTab/"+ ModuleSN + "_ConfigTab" + TimeIndex        
        self.CaliConfigTabUpdate(ConfPath)    

        PowerCaliFlag = 0
        RxVOASweepFlag = 0
        for ModeIndex in self.CaliModeIndex:
            SetModeStatus = self.Common.SetTransceiverMode(ModeIndex,self.ModeList[ModeIndex])
            if SetModeStatus == 0:
                break
            self.Common.SetModuleFreq(self.CaliFreq)
            b.mdio_write(0xb410, TarPower * 100)
            b.pin_set('LPW',0)
            b.pin_set('TXD',0)
            if self.Common.ModuleCheckReg(0xb016,0x20,1,180):
                print('Module is Ready!')
            else:
                print('Module is not Ready! Please Check...')
                break

            self.CaliCondition.InstrumentInit(self.CaliFreq,ModeIndex)
            
            DataPath = "CaliData/" + ModuleSN + '_' + self.ModeList[ModeIndex] + \
                   time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))

            [DrvPkdTar, DrvGainInit, DrvPkdOffset, DrvStep, DrvScope] = self.Params.DrvParamModeInit(self.DrvVendor,self.ModeList[ModeIndex])
            [TarPower, RxAgcRef, OSNRInit, VGAParms] = self.Params.CaliParamInit(self.ModeList[ModeIndex])
            
            self.CaliCase.Tx_DriverPKDTarSet(DrvPkdTar, DrvGainInit, DrvPkdOffset, DrvStep * 3)
            self.CaliCase.VGAInit()

            self.CaliCase.ModuleOSNRSet(30,0.5)
            self.CaliCase.ModuleRxPowerSet(TEST_RX_POWER,1)
            self.CaliCase.Rx_TIAOAInit(RxAgcRef[0],RxAgcRef[1])
            LockSta = self.Common.CheckModuleLocked()
            if LockSta == 0:
                print('Module not locked!!')
                return 0

            if PowerCaliFlag == 0:
                self.PowerCali(DataPath)
                self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
                self.ConfigTab.CaliDataSave(ConfPath,self.ModeList[0], self.ModuleData)
                PowerCaliFlag = 1

            self.CaliCase.ModuleOSNRSet(OSNRInit + 3,0.1)
            self.CaliCase.ModuleRxPowerSet(TEST_RX_POWER,1)            
            
            TxSkewInit = self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[8]]
            RxSkewInit = self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[9]]
            
            if RxVOASweepFlag == 0:
                self.CaliCase.Rx_VOAInit()
                
            self.CaliCase.Tx_DriverGainSweep(DataPath, DrvScope, DrvStep)            
            [CaliDrvGain, CaliDrvPeaking, CaliSOA] = self.CaliCase.Tx_CdmPowerAdjust(DataPath,DrvStep,TarPower + 1)
            CaliVga = self.CaliCase.VGAOptimize(DataPath, VGAParms[0], VGAParms[1])
            CaliTxSkew = self.CaliCase.Tx_SkewSweep(Path = DataPath, SkewInit = TxSkewInit, scope = 0.1, step = 0.02)
            CaliRxOA = self.CaliCase.Rx_TIAOASweep(Path = DataPath, Mid = None,scope = 0.1,Step = 0.02)
            CaliRxSkew = self.CaliCase.Rx_SkewSweep(Path = DataPath, SkewInit = RxSkewInit,scope = 6)
            CaliHeaterDac = self.CaliCase.Tx_HeaterDacRecord()
            [CaliSiopCoeff,PIRecord] = self.CaliCase.PowerSignalCali(DataPath,self.GcLimit)
            [CaliAttList,CaliVolList] = self.CaliCase.Rx_VOASweep(DataPath,CaliSiopCoeff)

            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[8]] = CaliTxSkew
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[9]] = CaliRxSkew
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[10]] = CaliDrvGain
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[11]] = CaliDrvPeaking
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[13]] = CaliVga
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[14]] = TarPower
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[15]] = CaliHeaterDac
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[16]] = CaliRxOA
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[17]] = PIRecord
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[18]] = CaliSiopCoeff
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[19]][0] = CaliAttList
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[19]][1] = CaliVolList
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[21]] = CaliSOA

            self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
            # print(self.ModuleData)
            self.ConfigTab.CaliDataSave(ConfPath,self.ModeList[ModeIndex],self.ModuleData)
            b.pin_set('LPW',1)
            time.sleep(1)

        downloadNewConfigFile(self.flash, ConfPath + ".xlsx")
        print('TimeCost:',time.time() - TimeStart)

            
            
            
    def test(self):
        Port = input("inpurt port:")
        self.b.port = 'COM' + Port
        b = self.b

        from chameleon.canopus import Canopus
        dsp = Canopus(b)
        # print(self.CaliDataDict[self.ModeList[1]][self.CaliItemName[8]])

        # self.Common.Disable_RxVOALoop()
        # print(self.CaliCase.PowerSignalCali('test',[0.4,2.2]))
        
        # print(self.CaliCase.ModuleOSNRSet(30,0.01))
        # self.CaliCondition.SetASEVOASwitch(0)
        # print(self.CaliCondition.ReadTxPower())
        # self.CaliCase.ModuleRxPowerSet(-10,1)
        # self.CaliCase.Rx_TIAOASweep(Path = 'test', Mid = None,scope = 0.16,Step = 0.03)
        
        # self.cfg.export('test.xlsx') 

        # ConfFile = 'ConfTab/A0921700003aCFP2_ConfigTab_001.xlsx'
        # [self.ModeList,self.CaliDataDict,self.CaliItemName] = self.ConfigTab.CaliDataDemoGet(ConfFile) 
        

        # self.CaliCase.Tx_CdmPowerAdjust(None,5,-2 + 2.5)
        # self.CaliCase.Tx_Mute([0,0,0,0])

        # self.CaliCondition.OTFInit(193.6,1)
        # self.CaliCondition.OTFGet()
        self.CaliCase.Tx_VOA_Sweep()


        

Calibration = Calibration(193.6)

# Calibration.CaliRun() 
Calibration.test()
