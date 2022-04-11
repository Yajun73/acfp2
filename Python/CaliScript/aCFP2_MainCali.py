
import sys
sys.path.append('..')
import time

from CaliCase import CALICASE
from TestCase import TESTCASE
from ConfigTab import CONFIGTAB
from CaliCondition import CALICONDITION
from Common import COMMON
from Parameter import PARAMETER
from chameleon.apc import APC
from chameleon.abc import ABC


from chameleon.broker import Broker
from chameleon.flash import Flash
from chameleon.configuration import Configuration
from chameleon.common import downloadConfigFile


TEST_RX_POWER = -10

class Calibration:
    def __init__(self, CaliFreq):
        self.b = Broker()
        self.b.port = 'COM' + input("input port:")
        self.CaliFreq = CaliFreq
        self.ConfigTab = CONFIGTAB()
        self.CaliCondition = CALICONDITION()
        self.CaliCase = CALICASE(self.b)
        self.TestCase = TESTCASE(self.b)
        self.cfg = Configuration(self.b)
        self.abc = ABC(self.b)
        self.apc = APC(self.b)
        self.flash = Flash(self.b)
        self.Common = COMMON(self.b)
        self.Params = PARAMETER()

        self.LineSymbolRate = self.Params.LineSymbolRate()
        self.lrx_osr = self.Params.LineRx_osr()
        self.aCDMDataFile = 'ConfigDemo/EDT_Files_for_aCDM_new.xlsx'
        self.TestDataFile = 'ModuleTestData.xlsx'
        [self.DefaultDacList, self.Child_Vpi, self.Parent_Vpi, self.IL_MAX_Cali_Deta] = [None, None, None, None]
        self.VB_KB = None
        self.HeaterDacRecordList = [None, None, None]

        self.Tx_Rx_PowerCaliFlag = 1
        self.Rx_TIA_OACaliFlag = 1
        self.TxSkewCaliFlag = [1, 1] ##400G 16QAMps/200G QPSK/400G 16QAM/400ZR share, 200G 16QAMps
        self.TxSkewCali = [[], [], [], [], [], []]
        self.RxSkewCaliFlag = 1
        self.RxSkewCali = [[], [], [], [], [], []]

        [self.ModeList, self.CaliDataDict, self.CaliItemName] = self.ConfigTab.CaliDataDemoGet('aCFP2_Demo_ConfigTab_Inphi.xlsx')
        self.ModuleData = [self.ModeList, self.CaliDataDict, self.CaliItemName]
        self.CaliModeIndexList = None
        self.CaliMode = None
        self.CaliModeIndex = 0
        self.DefaultSignalType = None
        self.DefaultLineMapping = None
        self.DrvVendor = None
        self.RxVOAMinAttVol = None
        self.DefaultTxPower = None


    def CaliAllModeInit(self):
        '''
        Init all self.CaliMode in ModeList, cali index sequence(CaliModeIndexList)
        '''
        [ModeList,CaliDataDict,CaliItemName] = [self.ModeList,self.CaliDataDict,self.CaliItemName]

        CaliMode = []
        for Index in range(len(ModeList)):
            if 0 == Index:
                continue
            CaliMode.append(ModeList[Index])

        SignalTypeNameList = ["100GE","400GE","OTL","FlexO"]
        SignalTypList = [5,6,1,2]
        print("SignalTypeList:\n0:100GE\n1:400GE\n2:OTL\n3:FlexO")
        j = 0
        DefaultSignalType = 0
        while(j < 50):
            IndexTmp = int(input("Default signal type index: \t"))
            if 0 <= IndexTmp <= 3:
                DefaultSignalType = SignalTypList[IndexTmp]
                break
            else:
                print("please input 0 to 3 \t")
                j = j + 1

        self.CaliModeIndexList = [4, 1, 3, 2, 6] # index sequence in ModeList of PARAMETER
        self.CaliMode = CaliMode #ModeList[Index]
        self.DefaultSignalType = DefaultSignalType
        self.DefaultLineMapping = self.Params.ModeSignalTypeAndLineMaping(DefaultSignalType)

    def CaliSingleModeInit(self):
        '''
        Init selected self.CaliMode in ModeList, cali index sequence(CaliModeIndexList)
        '''
        [ModeList,CaliDataDict,CaliItemName] = [self.ModeList,self.CaliDataDict,self.CaliItemName]

        CaliModeIndex = []
        CaliMode = []

        for i in range(len(self.ModeList)):
            if i == 0:
                continue
            j = 0
            while(j < 50):
                IndexTmp = input(self.ModeList[i] + ":\t"+"DspMode if need Test: y/n \t")
                if IndexTmp == "y":
                    CaliModeIndex.append(i)
                    CaliMode.append(self.ModeList[i])
                    break
                elif IndexTmp == "n":
                    break
                else:
                    print("please input 'y' or 'n'")
                    j = j + 1


        SignalTypeNameList = ["100GE","400GE","OTL","FlexO"]
        SignalTypList = [5,6,1,2] #Signal_Type in canopus_enum.py
        print("SignalTypeList:\n0:100GE\n1:400GE\n2:OTL\n3:FlexO")
        j = 0
        DefaultSignalType = 0
        while(j < 50):
            IndexTmp = int(input("Default signal type index: \t"))
            if 0 <= IndexTmp <= 3:
                DefaultSignalType = SignalTypList[IndexTmp]
                break
            else:
                print("please input 0 to 3 \t")
                j = j + 1

        self.CaliModeIndexList = CaliModeIndex # selected CaliModeIndex List from ModeList of PARAMETER
        self.CaliMode = CaliMode        # selected CaliMode List from ModeList of PARAMETER
        self.DefaultSignalType = DefaultSignalType
        self.DefaultLineMapping = self.Params.ModeSignalTypeAndLineMaping(DefaultSignalType)

    def CaliConfigTabUpdate(self,ConfPath):
        '''
        export ConfPath, copy demo data to ConfPath,then read and modify(VB_KB,DefaultSignalType) data in ConfPath and save to module-flash
        '''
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

        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[0]] = self.Params.DefaultDSPMode() ##Default DSP mode
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[5]] = self.VB_KB

        for Mode in self.CaliMode:
            self.CaliDataDict[Mode][self.CaliItemName[14]] = self.DefaultTxPower
            self.CaliDataDict[Mode][self.CaliItemName[15]] = self.DefaultDacList
            self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
            self.ConfigTab.CaliDataSave(ConfPath,Mode,self.ModuleData)

            if Mode == 'C_400G_16QAM_ZR_400GE' or Mode == 'C_400G_16QAM_ZR_4x100GE' or Mode == 'Common':
                continue
            for i in range(4):
                if self.CaliDataDict[Mode][self.CaliItemName[22]][0][i] != 0:
                    self.CaliDataDict[Mode][self.CaliItemName[22]][0][i] = self.DefaultSignalType
                    self.CaliDataDict[Mode][self.CaliItemName[22]][1][i] = self.DefaultLineMapping

        downloadConfigFile(self.flash, ConfFile)

        b.pin_set('MRST',0)
        time.sleep(0.5)
        b.pin_set('MRST',1)
        time.sleep(0.5)
        b.pin_set('LPW',1)
        time.sleep(1)

    def ModuleInit(self):
        '''
        init params about cdm(VB_KB, Child_Vpi, Parent_Vpi, DefaultTxPower, IL_MAX_Cali_Deta, DefaultDacList)
        '''
        CDM_SN = input('Please in put aCDM LOT_ID such as 50MSxx or 60MSxx :')
        aCDMData = self.ConfigTab.aCDM_Data(self.aCDMDataFile, CDM_SN)
        [self.VB_KB, self.DefaultDacList, self.Child_Vpi, self.Parent_Vpi, IL_max, IL_cali_RT] = aCDMData
        self.IL_MAX_Cali_Deta = IL_max - IL_cali_RT
        if self.IL_MAX_Cali_Deta == 0:
            IL = [0, 0]
            InputStr = ['please input aCDM max IL:',
                        'please input aCDM IL nearby 193.3THz :']
            for i in range(2):
                while(True):
                    IL[i] = float(input(InputStr[i]))
                    if IL[i] > 0:
                        break
                    else:
                        print('IL_deta must larger than 0')

            IL_max = IL[0]
            IL_cali_RT = IL[1]
            self.IL_MAX_Cali_Deta = IL_max - IL_cali_RT

        if self.VB_KB == None:
            VB = [0, 0]
            InputStr = ['please input VB_K:',
                        'please input VB_B:']
            for i in range(2):
                VB[i] = float(input(InputStr[i]))
            self.VB_KB = VB


        if 7.5 < IL_max <= 8.5:
            self.DefaultTxPower = -4
        elif 6.5 < IL_max <= 7.5:
            self.DefaultTxPower = -3
        elif 4.5 < IL_max <= 6.5:
            self.DefaultTxPower = -2
        elif IL_max <= 4.5:
            self.DefaultTxPower = 0
        else:
            print('aCDM IL is out of range!!!!')

        # print(self.DefaultTxPower)
        if self.Child_Vpi == None:
            self.Child_Vpi = 0.7
        if self.Parent_Vpi == None:
            self.Parent_Vpi = 0.7

        print(self.VB_KB, self.Child_Vpi, self.Parent_Vpi, self.DefaultTxPower, self.IL_MAX_Cali_Deta, self.DefaultDacList)

    def PowerCali(self, DataPath): ##Only for one mode
        VOASetList = self.CaliDataDict[self.ModeList[0]][self.CaliItemName[4]][0]
        TxPowerCoeff = self.CaliCase.Tx_PowerFit(DataPath, VOASetList)
        RxPowerCoeff = self.CaliCase.Rx_PowerFit(DataPath)

        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[2]] = TxPowerCoeff[0]     ##TxPD [k,b]
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[4]][1] = TxPowerCoeff[1]  ##[VOA_ATT_list]
        self.CaliDataDict[self.ModeList[0]][self.CaliItemName[3]] = RxPowerCoeff        ##RxPD [k,b]

    def TxSkewCalibration(self, FilePath, TxSkewInit):
        if (self.TxSkewCaliFlag[0] == 1 and self.CaliModeIndex != 2) or (self.TxSkewCaliFlag[1] == 1 and self.CaliModeIndex == 2):
            DSPValue =[]
            if self.ModeList[self.CaliModeIndex] != 'C_400G_16QAM_ZR_400GE':
                DSPValue = self.Common.Disable_DSPTxSkewCompensation()
            CaliTxSkew = self.CaliCase.Tx_SkewSweep(Path = FilePath, SkewInit = TxSkewInit, scope = 0.2, step = 0.04)
            if self.ModeList[self.CaliModeIndex] != 'C_400G_16QAM_ZR_400GE':
                self.Common.Enable_DSPTxSkewCompensation(DSPValue)

            if self.CaliModeIndex == 1 or self.CaliModeIndex == 3:
                self.TxSkewCaliFlag[0] = 0
                self.TxSkewCali[0] = [int(round(x*192/192)) for x in CaliTxSkew]       #200G QPSK
                self.TxSkewCali[2] = [int(round(x*192/192)) for x in CaliTxSkew]       #400G 16QAM
                self.TxSkewCali[3] = [int(round(x*512/192)) for x in CaliTxSkew]       #400G 16QAMps
                self.TxSkewCali[5] = [int(round(x*512/192)) for x in CaliTxSkew]       #400ZR
            elif self.CaliModeIndex == 4 or self.CaliModeIndex == 6:
                self.TxSkewCaliFlag[0] = 0
                self.TxSkewCali[0] = [int(round(x*192/512)) for x in CaliTxSkew]       #200G QPSK
                self.TxSkewCali[2] = [int(round(x*192/512)) for x in CaliTxSkew]       #400G 16QAM
                self.TxSkewCali[3] = [int(round(x*512/512)) for x in CaliTxSkew]       #400G 16QAMps
                self.TxSkewCali[5] = [int(round(x*512/512)) for x in CaliTxSkew]       #400ZR
            elif self.CaliModeIndex == 2:
                self.TxSkewCaliFlag[1] = 0
                self.TxSkewCali[1] = CaliTxSkew
        else:
            self.CaliCase.Tx_SkewSet(self.TxSkewCali[self.CaliModeIndex - 1],0)

    def RxSkewCalibration(self, FilePath, RxSkewInit):
        if self.RxSkewCaliFlag == 1:
            self.RxSkewCaliFlag = 0
            CaliRxSkew = self.CaliCase.Rx_SkewSweep(Path = FilePath, SkewInit = RxSkewInit,scope = 6)

            for i in range(6):
                self.RxSkewCali[i] = [int(round(x / self.LineSymbolRate[self.CaliModeIndex] * self.LineSymbolRate[i] *
                    self.lrx_osr[i]/self.lrx_osr[self.CaliModeIndex])) for x in CaliRxSkew]
        else:
            self.CaliCase.Rx_SkewSet(self.RxSkewCali[self.CaliModeIndex - 1])


    def OSNRCali(self, DataPath, OSNRInit, BerTH, CaliSiopCoeff): ##for all mode independent
        RxPowerList = [-9, -13, -17]
        OSNRDeta = 0
        Coeff = []
        for RxPowerSet in RxPowerList:
            Coeff.append(self.CaliCase.OSNRMonSweep(DataPath, OSNRInit + OSNRDeta, BerTH, RxPowerSet, CaliSiopCoeff))
        return [Coeff, RxPowerList]

    def CaliRun(self):
        TimePoint1 = time.time()
        b = self.b
        CaliRxOA = []
        ModuleSN = self.Common.ModuleSNGet()
        self.DrvVendor = self.Common.ModuleDriverVendorGet()
        print('DriverVendor:', self.DrvVendor)
        ConfPath = "ConfTab/"+ ModuleSN + "_ConfigTab" + time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))

        CaliModeType = int(input('Cali Mode Type: 0(all Mode) or 1(single mode) :'))
        if CaliModeType == 0:
            self.CaliAllModeInit()
        else:
            self.CaliSingleModeInit()

        self.ModuleInit()
        self.CaliConfigTabUpdate(ConfPath)

        TestItemName = ['SN',
                        'Mode',
                        'CaliCostTime/s',
                        'SOASet/mA',
                        'Power_MAX_X',
                        'Power_MAX_Y',
                        'Power_max_max_max',
                        'Power_min_min_quad',
                        'Modulation_PBO + 3',
                        'DrvGain0',
                        'DrvGain1',
                        'DrvGain2',
                        'DrvGain3',
                        'DrvPkd0',
                        'DrvPkd1',
                        'DrvPkd2',
                        'DrvPkd3',
                        'OSNRTolerance@Pin=-10dBm',
                        'berTH@Pin=-10dBm']

        # HeaterDacRecordListTmp = [None, None, None]  ##max_X, max_Y, max_max_max
        SiopFlagTmp = 1                     ##for 200G 16QAMps

        self.CaliCondition.InstrumentInit(self.CaliFreq, self.CaliModeIndexList[0])

        for ModeIndex in self.CaliModeIndexList:
            TimeStart = time.time()
            self.CaliModeIndex = ModeIndex

            SetModeStatus = self.Common.SetTransceiverMode(ModeIndex, self.ModeList[ModeIndex])
            if SetModeStatus == 0:
                return 0

            self.Common.SetModuleFreq(self.CaliFreq)
            b.pin_set('LPW',0)
            b.pin_set('TXD',0)
            if self.Common.ModuleCheckReg(0xb016,0x20,1,180):
                print('Module is Ready!')
            else:
                print('Module is not Ready! Please Check...')
                break

            self.Common.Disable_RxVOALoop()
            self.Common.Enable_DrvGainCtrl(0)
            self.CaliCondition.OTFInit(self.CaliFreq, ModeIndex)

            DataPath = "CaliData/" + ModuleSN + '_' + self.ModeList[ModeIndex] + \
                   time.strftime('_%Y-%m-%d_%H%M%S',time.localtime(time.time()))

            [DrvPkdTar, DrvGainInit, DrvPkdOffset, DrvStep] = self.Params.DrvParamModeInit(self.DrvVendor,self.ModeList[ModeIndex])
            [TarPower, RxAgcRef, OSNRInit, BerTH, VGAParms] = self.Params.CaliParamInit(self.ModeList[ModeIndex])

            # self.Common.ModuleOSNRSet(OSNRInit + 3,0.5)
            self.CaliCondition.SetASEVOA(10)
            self.Common.ModuleRxPowerSet(TEST_RX_POWER, 1)

            if self.DefaultDacList != None:
                self.Common.HeaterDacSet(self.DefaultDacList)

            if self.RxVOAMinAttVol == None:
                self.RxVOAMinAttVol = self.CaliCase.Rx_VOAInit()
            else:
                self.Common.SetRxVOA(self.RxVOAMinAttVol)

            if self.Rx_TIA_OACaliFlag == 1:
                self.CaliCase.Rx_TIAOAInit(RxAgcRef[0], RxAgcRef[1])
            else:
                self.Common.TiaOADacSet(CaliRxOA)

            self.CaliCase.Tx_DriverPKDTarSet(DrvPkdTar, DrvGainInit, DrvPkdOffset, DrvStep * 5)
            self.CaliCase.VGAInit()

            if self.DefaultDacList != None:
                self.Common.HeaterDacSet(self.DefaultDacList)
            time.sleep(5)

            LockSta = self.Common.CheckModuleLocked()
            if LockSta == 0:
                print('Module not locked!!')
                return 0

            TxSkewInit_Conf = self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[8]]
            RxSkewInit_Conf = self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[9]]
            SOA_Coeff = self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[21]]

            self.apc.service = 0
            self.CaliCase.Tx_DriverBalance(DataPath, DrvStep * 2, 0.2)
            [CaliDrvGain, CaliDrvPeaking, CaliSOA] = self.CaliCase.Tx_CdmPowerAdjust(DataPath, DrvStep, self.DefaultTxPower + 0.5, self.IL_MAX_Cali_Deta)
            CaliVga = self.CaliCase.VGAOptimize(DataPath, VGAParms[0], VGAParms[1])

            if self.DefaultDacList == None:
                self.DefaultDacList = self.Common.HeaterDacGet()
                self.Common.HeaterDacCheck(self.DefaultDacList, self.Child_Vpi, self.Parent_Vpi, 'Child')
            self.DefaultDacList = self.Common.HeaterDacGet()

            [MaxMaxMaxTxPowerList, MinMinQuadTxPower, HeaterDacRecordListTmp] = self.CaliCase.Tx_Max_Max_MAX(DataPath, self.DefaultDacList, self.HeaterDacRecordList, CaliSOA/1000, self.Child_Vpi, self.Parent_Vpi)

            if self.HeaterDacRecordList[2] == None:
                self.HeaterDacRecordList = HeaterDacRecordListTmp

            if self.Tx_Rx_PowerCaliFlag == 1:
                self.PowerCali(DataPath)
                self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
                self.ConfigTab.CaliDataSave(ConfPath,self.ModeList[0], self.ModuleData)
                self.Tx_Rx_PowerCaliFlag = 0
            self.Common.ModuleOSNRSet(OSNRInit + 3,0.5)
            self.Common.ModuleRxPowerSet(TEST_RX_POWER, 1)

            self.apc.service = 1
            time.sleep(2)
            self.TxSkewCalibration(DataPath, TxSkewInit_Conf)
            self.RxSkewCalibration(DataPath, RxSkewInit_Conf)
            SiopCoeffTmp = 0
            CaliSiopCoeff = 0
            CaliSiopCoeffTmp = 0
            PIRecord = 0
            PIRecordTmp = 0
            CaliAttList= 0
            CaliVolList = 0


            if self.Rx_TIA_OACaliFlag == 1:
                CaliRxOA = self.CaliCase.Rx_TIAOASweep(Path = DataPath, Mid = 0.75,scope = 0.25,Step = 0.04)
                [CaliSiopCoeff, PIRecord] = self.CaliCase.PowerSignalCali(DataPath, self.Params.RxGcLimit())
                [CaliAttList, CaliVolList] = self.CaliCase.Rx_VOASweep(DataPath, CaliSiopCoeff)
                self.Rx_TIA_OACaliFlag = 0
                if self.ModeList[ModeIndex] == 'C_200G_16QAM_PS':
                    SiopFlagTmp = 0

            if self.ModeList[ModeIndex] == 'C_200G_16QAM_PS':
                if SiopFlagTmp != 0:
                    [CaliSiopCoeffTmp, PIRecordTmp] = self.CaliCase.PowerSignalCali(DataPath, self.Params.RxGcLimit())
                    SiopCoeffTmp = CaliSiopCoeffTmp
            else:
                SiopCoeffTmp = CaliSiopCoeff

            [OSNRMonCoeffs, RxPowerList] = self.OSNRCali(DataPath, OSNRInit, BerTH, SiopCoeffTmp)

            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[8]] = self.TxSkewCali[ModeIndex - 1]
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[9]] = self.RxSkewCali[ModeIndex - 1]
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[10]] = CaliDrvGain
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[11]] = CaliDrvPeaking
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[13]] = CaliVga
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[14]] = TarPower
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[15]] = self.DefaultDacList
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[16]] = CaliRxOA

            if self.ModeList[ModeIndex] == 'C_200G_16QAM_PS':
                self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[17]] = PIRecordTmp
                self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[18]] = CaliSiopCoeffTmp
            else:
                self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[17]] = PIRecord
                self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[18]] = CaliSiopCoeff

            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[19]][0] = CaliAttList
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[19]][1] = CaliVolList

            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[20]][0][0] = len(OSNRMonCoeffs)
            SiopMon = []
            for i in range(len(OSNRMonCoeffs)):
                self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[20]][i + 1] = OSNRMonCoeffs[i]
                SiopMon.append(OSNRMonCoeffs[i][0])

            SOA_Coeff[0] = CaliSOA
            SOA_Coeff[3] = CaliSOA + SOA_Coeff[2]**2 / (4 * SOA_Coeff[1])
            self.CaliDataDict[self.ModeList[ModeIndex]][self.CaliItemName[21]] = SOA_Coeff
            self.ModuleData = [self.ModeList,self.CaliDataDict,self.CaliItemName]
            self.ConfigTab.CaliDataSave(ConfPath,self.ModeList[ModeIndex],self.ModuleData)

            [OSNRTolerance, Ber] = self.TestCase.OSNRToleranceTest(OSNRInit, BerTH, TEST_RX_POWER, 'Rough')
            TimeCost = round(time.time() - TimeStart)
            print('TimeCost:', TimeCost)

            TestItemName = TestItemName + ['SiopMon@' + str(x) + 'dBm' for x in RxPowerList]
            TestData = [ModuleSN, self.ModeList[ModeIndex], TimeCost, CaliSOA] + MaxMaxMaxTxPowerList + [MinMinQuadTxPower] + [MaxMaxMaxTxPowerList[2] - MinMinQuadTxPower] + \
                                    CaliDrvGain +  CaliDrvPeaking + [OSNRTolerance, Ber] + SiopMon

            self.ConfigTab.SaveTestData(self.TestDataFile, TestItemName, TestData)

            b.pin_set('LPW',1)
            time.sleep(1)

        downloadConfigFile(self.flash, ConfPath + ".xlsx")
        print('All TimeCost:', time.time() - TimePoint1)

    def test(self):
        b = self.b
        from chameleon.canopus import Canopus
        from chameleon.canopus_api import CanopusApi
        from chameleon.apc import APC
        from chameleon.ddm import DDM
        from chameleon.abc import ABC
        from chameleon.aout import Aout
        from chameleon.cdm import DriverSPI

        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        ddm = DDM(b)
        apc = APC(b)
        abc = ABC(b)
        cdm = DriverSPI(b)

        # self.CaliModeIndex = 4
        # for i in range(6):                
        #     self.RxSkewCali[i] = [int(round(x / self.LineSymbolRate[self.CaliModeIndex] * self.LineSymbolRate[i] * 
        #         self.lrx_osr[i]/self.lrx_osr[self.CaliModeIndex])) for x in [-5,10]] 

        # print(self.RxSkewCali)

        # MuteList = [[1,1,0,0], [0,0,1,1], [1,1,1,1]]
        # CheckChildLaneList = [[1, 2], [4, 5], [1, 2, 4, 5]]  ##X, Y, XY
        # for Polarization in [1]:  ## the order: max_max_max: ALL, Y, X
        #     print(Polarization)
        #     self.Common.Tx_MuteApi(MuteList[Polarization])            

        #     for k in CheckChildLaneList[2]:
        #         if k in CheckChildLaneList[Polarization]:
        #             print(k,0)
        #             self.abc.polarity_set(k, 0)
        #         else:
        #             self.abc.polarity_set(k, 1)
        #             print(k,1)


        # self.Common.Disable_RxVOALoop()
        # self.Common.Enable_DrvGainCtrl(0)        
        # apc.service = 0
        # time.sleep(2)        

        if self.DefaultDacList == None:
                self.DefaultDacList = self.Common.HeaterDacGet()
                self.Common.HeaterDacCheck(self.DefaultDacList, self.Child_Vpi, self.Parent_Vpi, 'Child')
        self.DefaultDacList = self.Common.HeaterDacGet()
        print(self.DefaultDacList)

        a = self.CaliCase.Tx_Max_Max_MAX(None, self.DefaultDacList, self.HeaterDacRecordList, 340/1000, 0.68, 0.35)
        print(a)

        # self.CaliCase.Tx_CdmPowerAdjust(None, 1, -2 + 0.5, 0.7750)
        # print(self.Common.GetMSEAvg(1))
        # print(self.Common.GetMSEAvg_RegValue(2))
        # self.Common.Disable_RxVOALoop()
        # time.sleep(2

        # print(self.Common.GetSiopDDM(SiopCoeffTmp))
        # [OSNRMonCoeffs, RxPowerList] = self.OSNRCali(None, 15.8, 2.4e-2, SiopCoeffTmp) 
        # print(OSNRMonCoeffs)
        # self.ModuleInit()
        # self.Common.Disable_RxVOALoop()
        # self.Common.Enable_DrvGainCtrl(0)

        # self.CaliCondition.OTFInit(self.CaliFreq, 1)
        # SiopCoeffTmp = [-56.59544971, 418.3214182, -1225.221388, 1805.637819, -1395.265479, 508.4046542, -72.87030525]
        # print(self.Common.GetSiopDDM(SiopCoeffTmp))
        # for ModeIndex in  [4, 1, 3, 2, 6]:   
        # for ModeIndex in  [2]:                  
        #     SetModeStatus = self.Common.SetTransceiverMode(ModeIndex, self.ModeList[ModeIndex])
        #     self.Common.SetModuleFreq(self.CaliFreq)
        #     b.pin_set('LPW',0)
        #     b.pin_set('TXD',0)
        #     if self.Common.ModuleCheckReg(0xb016,0x20,1,180):
        #         print('Module is Ready!')                   
        #     self.CaliCondition.OTFInit(self.CaliFreq, ModeIndex)
        #     [TarPower, RxAgcRef, OSNRInit, BerTH, VGAParms] = self.Params.CaliParamInit(self.ModeList[ModeIndex])
        #     self.Common.Disable_RxVOALoop()
        #     self.Common.Enable_DrvGainCtrl(0)

        #     SiopCoeffTmp = [-56.59544971, 418.3214182, -1225.221388, 1805.637819, -1395.265479, 508.4046542, -72.87030525]

        #     SiopCoeffTmp = [-61.12092049,466.6637547,-1402.199275,2107.213901,-1651.920723,611.1075775,-86.26450134]

        #     [OSNRMonCoeffs, RxPowerList] = self.OSNRCali(None, OSNRInit, BerTH, SiopCoeffTmp)  
        #     print([OSNRMonCoeffs, RxPowerList])
        #     b.pin_set('LPW',1)
        #     time.sleep(1)


Calibration = Calibration(193.3)
# Calibration.test()
Calibration.CaliRun()