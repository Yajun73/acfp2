import sys
sys.path.append('..')

import ctypes
import math
import csv
import os
import struct
import time
import numpy as np

from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.abc import ABC
from chameleon.cdm import DriverSPI
from chameleon.apc import APC
from chameleon.ddm import DDM
        

from Common import COMMON
from CaliCondition import CALICONDITION

OSNR_VOA_POLARITY = 1
OSNRInit = 0.0


class TESTCASE:
    def __init__(self, broker):
        self.b = broker   
        self.Common = COMMON(self.b)
        self.CaliCondition = CALICONDITION() 

    def OSNRToleranceTest(self,OSNRInit = 30,BerTH = 2.3e-2,TarRxPower = -10, OSNRFineTuneFunc = None):
        Condition = self.CaliCondition
        TimeStart = time.time() 
        if OSNRFineTuneFunc == None:       
            BerOffset = 3e-4
        elif OSNRFineTuneFunc == 'Rough':
            BerOffset = 1e-4

        RxPowerOffset = 0.05
        
        ReadOSNRInit = self.Common.ModuleOSNRSet(OSNRInit,0.1)
        ASEVOAInit = Condition.GetASEVOA()
        ReadBerInit = self.Common.ReadModuleBer(2)[0]
        if ReadBerInit == 1.0:
            ReadOSNRInit = self.Common.ModuleOSNRSet(OSNRInit + 5,0.1)
            ASEVOAInit = Condition.GetASEVOA()
            ReadBerInit = self.Common.ReadModuleBer(2)[0]
        
        # print(ReadOSNRInit,ASEVOAInit,ReadBerInit,sep = '\t')

        if 0 < BerTH - ReadBerInit  < BerOffset:
            if OSNRFineTuneFunc == None:
                [OSNRTolerance,Ber] = self.OSNRFineTune(ASEVOAInit,TarRxPower)
            elif OSNRFineTuneFunc == 'Rough':
                [OSNRTolerance,Ber] = [Condition.ReadOSNR(), self.Common.ReadModuleBer(2)[0]]
        else:            
            if ReadBerInit > BerTH:
                Step = -0.4 * OSNR_VOA_POLARITY
            elif ReadBerInit < BerTH:
                Step = 0.4 * OSNR_VOA_POLARITY
                
            i = 0
            while(i < 50):                
                ASEVOASet = ASEVOAInit + Step * OSNR_VOA_POLARITY
                Condition.SetASEVOA(ASEVOASet)
                self.Common.ModuleRxPowerSet(TarRxPower,RxPowerOffset)
                time.sleep(5)
                ReadBerRead =  self.Common.ReadModuleBer(2)[0]
                # print(ASEVOASet,ReadBerRead,sep = '\t')
                if 0 < BerTH - ReadBerRead  < BerOffset:
                    if OSNRFineTuneFunc == None:
                        [OSNRTolerance,Ber] = self.OSNRFineTune(ASEVOAInit,TarRxPower)
                    else:                        
                        [OSNRTolerance,Ber] = [Condition.ReadOSNR(), self.Common.ReadModuleBer(2)[0]]
                    break                    
                else:
                    try:
                        k = (math.log(ReadBerRead/ReadBerInit,10))/(ASEVOASet - ASEVOAInit)
                        b = math.log(ReadBerRead,10) - k * ASEVOASet
                        Step = round((math.log(BerTH,10) - b )/ k  - ASEVOASet,4)
                        # print(k,b,Step,sep = '\t')         
                    except:                        
                        Step = -0.1
                        # print(Step,sep = '\t')     
                           
                    i = i + 1
                ReadBerInit = ReadBerRead                
                ASEVOAInit = ASEVOASet

                if i == 50:
                    print('Test outtime...')
        # print([OSNRTolerance,Ber])
        # print(time.time() - TimeStart)
        return [OSNRTolerance,Ber]  

    def OSNRFineTune(self,ASEVOAInit,TarRxPower):
        Condition = self.CaliCondition
        Step = 0
        FineTuneFlag = 0
        OSNRFlag = 0
        ASEVOASet = ASEVOAInit
        BerInit = self.Common.ReadModuleBer(10)
        print(BerInit)
        BerReadLst = BerInit
        BerReadEnd = BerInit

        StepInit = 0.05

        if BerInit[1] == 0:
            FineTuneDirection = 1
        else:
            FineTuneDirection = -1

        for i in range(50):
            print('OSNRFineTune TestCycle:',i)    
            if FineTuneFlag == 0:
                Step = StepInit * FineTuneDirection
                ASEVOASet = ASEVOASet + Step                
                Condition.SetASEVOA(ASEVOASet)
                self.Common.ModuleRxPowerSet(TarRxPower,0.1)       
                time.sleep(1)                   
                BerReadCur = self.Common.ReadModuleBer(10)
                
                if BerReadCur < BerReadLst and BerReadLst < BerReadEnd and Step < 0:
                    Step = StepInit
                if BerReadCur > BerReadLst and BerReadLst > BerReadEnd and Step > 0:
                    Step = -StepInit

                BerReadEnd = BerReadLst
                BerReadLst = BerReadCur
                if FineTuneDirection == 1:
                    if BerReadCur[1] != 0:
                        FineTuneFlag = 1  
                        FineStep = -0.075  
                elif FineTuneDirection == -1:
                    if BerReadCur[1] == 0:
                        FineTuneFlag = 1
                        FineStep = 0.075

                # print(BerReadLst, Step)
            if FineTuneFlag == 1:                
                ASEVOASet = ASEVOASet + FineStep
                Condition.SetASEVOA(ASEVOASet)
                self.Common.ModuleRxPowerSet(TarRxPower,0.1)  
                break                   
                
        time.sleep(1)
        BerTH = self.Common.ReadModuleBer(1)[0]
        OSNRTolerance = Condition.ReadOSNR()
        return [OSNRTolerance,BerTH]

    def OSNRFineTune_ErrCnt(self,ASEVOAInit,TarRxPower):
        Condition = self.CaliCondition
        RxPowerOffset = 0.05
        BerRecordCount = 10
        ASEVOASet = ASEVOAInit

        BerReadCur = self.Common.ReadModuleBer(10)

        for i in range(50):            
            if BerReadCur[1] == 0:
                break
            else:
                ASEVOASet = ASEVOASet - 0.05
                Condition.SetASEVOA(ASEVOASet)
                self.Common.ModuleRxPowerSet(TarRxPower, RxPowerOffset)  
            BerReadCur = self.Common.ReadModuleBer(10)

        BerTH = self.Common.ReadModuleBer(1)[0]
        OSNRTolerance = Condition.ReadOSNR()
        return [OSNRTolerance,BerTH]
    
    def RxPower_VS_Ber_Curve(self, Path, BerTH, CaseTempSet = None):    
        ddm = DDM(self.b)
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)
        

        print('RxPower_VS_Ber_Curve...')  
        
        RxPowerList = []
        BerList = []
        PowerComsumption = []
        RxPowerDDM = []
        SiopDDM = []
        DSP_LRX_Temp = []
        CaseTemp = []   

        self.CaliCondition.SetASEVOA(1)
        time.sleep(2)
        OSNRRead = self.CaliCondition.ReadOSNR()
        if  OSNRRead > 38 :
            self.CaliCondition.SetASEVOA(20)
            OSNRRead = self.Common.ModuleOSNRSet(38, 0.01)

        self.CaliCondition.SetRxVOA(2)
        time.sleep(2)
        RxPowerRead = self.CaliCondition.ReadRxPower()
        if RxPowerRead > 8:
            RxPowerRead = self.Common.ModuleRxPowerSet(8, 0.1)

        RxVOASet = self.CaliCondition.GetRxVOA()
        BerLst = self.Common.ReadModuleBer(1)

        if CaseTempSet!= None:
            self.Common.ModuleCaseTempSet(CaseTempSet, 1)
        
        BerMin = 0
        RxVOAStep = 2.18
        
        RxPowerList.append(RxPowerRead)
        BerList.append(BerLst)
        PowerComsumption.append(self.b.cfppwr)
        RxPowerDDM.append(ddm.rx_power)
        SiopDDM.append(ddm.siop)
        DSP_LRX_Temp.append(ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0)
        CaseTemp.append(ddm.case_temp)

        i = 0
        while(i < 300):      
            i = i + 1      
            RxVOASet = RxVOASet + RxVOAStep
            self.CaliCondition.SetRxVOA(RxVOASet)
            time.sleep(1)
            RxPowerRead = self.CaliCondition.ReadRxPower()
            BerCur = self.Common.ReadModuleBer(1)           

            if abs(BerCur[0] - BerTH) < 0.001:
                RxVOAStep = 0.025
            elif  0.001 < abs(BerCur[0] - BerTH) < 0.005:
                RxVOAStep = 0.1
            elif 0.005 < abs(BerCur[0] - BerTH) < 0.01:
                RxVOAStep = 0.2 
            elif 0.01 < abs(BerCur[0] - BerTH) < 0.021:
                RxVOAStep = 1

            print(RxPowerRead, BerCur, sep = '\t')

            RxPowerList.append(RxPowerRead)
            BerList.append(BerCur)
            PowerComsumption.append(self.b.cfppwr)
            RxPowerDDM.append(ddm.rx_power)
            SiopDDM.append(ddm.siop)
            DSP_LRX_Temp.append(ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0)
            CaseTemp.append(ddm.case_temp)

            if BerCur[1] > 1000 or BerCur[0] == 1.0:
                    break

            BerLst = BerCur

        if Path != None:
            DataRecordList = ['Rxpower', 'PreBer', 'Ucb', 'PowerComsumption', 'RxPowerDDM', 'Siop', 'CaseTemp', 'DSP_LRX_Temp']

            DataFile = open(Path+"TestData.csv",'a')
            DataFile.write("RxPower_VS_Ber_Curve\n")
            DataFile.write("{}\n".format('OSNR ='+ str(OSNRRead)))
            for i in range(len(DataRecordList)):
                DataFile.write("{},".format(DataRecordList[i]))
            DataFile.write("\n")                     
            DataFile.flush()
            for i in range(len(RxPowerList)):
                DataFile.write("{},{},{},{},{},{},{},{}\n".format(
                                                                RxPowerList[i], 
                                                                BerList[i][0], 
                                                                BerList[i][1], 
                                                                PowerComsumption[i],
                                                                RxPowerDDM[i],
                                                                SiopDDM[i],
                                                                CaseTemp[i],
                                                                DSP_LRX_Temp[i]))
            DataFile.flush()
            DataFile.close()

    def OSNR_VS_Ber_VS_RxPower_Curve(self, Path, OSNRInit, BerTH, RxPowerList, CaseTempSet = None):  
        print('OSNR_VS_Ber_Curve...')   
        ddm = DDM(self.b)

        for RxPowerSet in RxPowerList:
            OSNRList = []
            BerList = []
            PowerComsumption = []
            DSP_LRX_Temp = []
            CaseTemp = []

            i = 0
            self.CaliCondition.SetASEVOA(1)
            time.sleep(2)
            OSNRRead = self.CaliCondition.ReadOSNR()
            if  OSNRRead > 38 :
                self.CaliCondition.SetASEVOA(20)
                OSNRRead = self.Common.ModuleOSNRSet(38, 0.1)

            self.Common.ModuleRxPowerSet(RxPowerSet, 0.05)

            ASEVOASet = self.CaliCondition.GetASEVOA()
            BerLst = self.Common.ReadModuleBer(1)
            # print(OSNRRead, BerLst[0], BerLst[1], sep = '\t')
            if CaseTempSet != None:
                self.Common.ModuleCaseTempSet(CaseTempSet, 1)
            BerMin = 0
            ASEVOAStep = 3.18
            
            
            OSNRList.append(OSNRRead)
            BerList.append(BerLst)
            PowerComsumption.append(self.b.cfppwr)
            DSP_LRX_Temp.append(ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0)
            CaseTemp.append(ddm.case_temp)

            while(True):            
                ASEVOASet = ASEVOASet + ASEVOAStep
                self.CaliCondition.SetASEVOA(ASEVOASet)
                time.sleep(1)
                self.Common.ModuleRxPowerSet(RxPowerSet, 0.05)
                OSNRRead = self.CaliCondition.ReadOSNR()
                BerCur = self.Common.ReadModuleBer(1)            

                if abs(OSNRRead - OSNRInit) < 3:
                    ASEVOAStep = 0.5

                if abs(BerCur[0] - BerTH) < 0.001:
                    ASEVOAStep = 0.025
                elif  0.001 < abs(BerCur[0] - BerTH) < 0.005:
                    ASEVOAStep = 0.1
                elif 0.005 < abs(BerCur[0] - BerTH) < 0.01:
                    ASEVOAStep = 0.2 

                OSNRList.append(OSNRRead)
                BerList.append(BerCur)
                PowerComsumption.append(self.b.cfppwr)
                DSP_LRX_Temp.append(ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0)
                CaseTemp.append(ddm.case_temp)

                print(OSNRRead, BerCur[0], BerCur[1], sep = '\t')
                if BerCur[1] > 1000 or BerCur[0] == 1.0:
                    break
                BerLst = BerCur
                
            if Path != None:
                DataRecordList = ['OSNR','PreBer','Ucb', 'PowerComsumption','CaseTemp', 'DSP_LRX_Temp']

                DataFile = open(Path+"TestData.csv",'a')
                DataFile.write("OSNR_VS_Ber_Curve\n")
                DataFile.write("{},{}\n".format('RxPower =', RxPowerSet))

                for i in range(len(DataRecordList)):
                    DataFile.write("{},".format(DataRecordList[i]))
                DataFile.write("\n")               
                
                for i in range(len(OSNRList)):
                    DataFile.write("{},{},{},{},{},{}\n".format(
                                                OSNRList[i], 
                                                BerList[i][0], 
                                                BerList[i][1], 
                                                PowerComsumption[i],
                                                CaseTemp[i],
                                                DSP_LRX_Temp[i]))
                DataFile.flush()
                DataFile.close()
    
    def OSNRTolerance_VS_RxPower_Curve(self, Path, RxPowerList, OSNRInit, BerTH): 
        print('OSNRTolerance_VS_RxPower_Curve...')    
        OSNRList = []
        BerList = []

        for RxPower in RxPowerList:
            [OSNRTolerance, Ber] = self.OSNRToleranceTest(OSNRInit, BerTH, RxPower)
            OSNRList.append(OSNRTolerance)
            BerList.append(Ber)
            print(RxPower, OSNRTolerance, Ber, sep = '\t')

        if Path != None:
            DataFile = open(Path+"TestData.csv",'a')
            DataFile.write("OSNRTolerance_VS_RxPower_Curve\n")
            DataFile.write("{},{},{}\n".format('RxPower','OSNR','Ber'))
            DataFile.flush()
            for i in range(len(RxPowerList)):
                DataFile.write("{},{},{}\n".format(RxPowerList[i], OSNRList[i], BerList[i]))
            DataFile.flush()
            DataFile.close() 

    def PowerBalance_VS_Freq(self, Path, FreqStepTHz, DspModeIndex, CaseTempSet = None):
        print('PowerBalance_VS_Freq...')    
        apc = APC(self.b)
        VOADAC = Aout(self.b,'TX_VOA_DAC')
        SOADAC = Aout(self.b,'SOA_DAC')

        TestDone = 0
        [FreqStart, FreqEnd] = self.Common.GetFreqRange()

        FreqList = []
        SOACurrent = []
        Power = [[],[],[],[],[],[],[]]

        self.CaliCondition.SetASEVOA(1)
        self.Common.ModuleRxPowerSet(-10, 0.1)
        if CaseTempSet != None:
            self.Common.ModuleCaseTempSet(CaseTempSet, 1)
        for i in range(1000):
            FreqSet = FreqStart + i * FreqStepTHz
            if FreqSet >= FreqEnd:
                FreqSet = FreqEnd
                TestDone = 1
            
            self.CaliCondition.OTFSetFreq(FreqSet)
            self.Common.SetModuleFreq(FreqSet)
            FreqList.append(FreqSet)            
            time.sleep(2)
            ABCTime = self.Common.CheckABCReady(100) + 2
            APCTime = self.Common.CheckAPCReady(100) + ABCTime
            LockedTime = self.Common.ModuleCheckReg(0x9007,0xFF,1,60) + APCTime

            if LockedTime != 0:
                print('Change Freq %3.5f Success! time: %2.2f'%(FreqSet,LockedTime))              
            else:
                print('Change Freq %3.5f Fail!'%(FreqSet))
                break
            time.sleep(2)
            apc.service = 0
            time.sleep(0.5)
            VOADAC.aval = 0
            SOACurrent.append(SOADAC.aval)
            time.sleep(2)
            CDMPower = self.CaliCondition.ReadTxPower()

            for i in range(4):
                MuteList = [1,1,1,1]
                MuteList[i] = 0
                self.Common.Tx_MuteApi(MuteList)
                time.sleep(2)
                PowerIQ = self.CaliCondition.ReadTxPower()
                Power[i].append(PowerIQ)

            self.Common.Tx_MuteApi([0,0,1,1])
            time.sleep(2)
            PowerX = self.CaliCondition.ReadTxPower()
            self.Common.Tx_MuteApi([1,1,0,0])
            time.sleep(2)
            PowerY = self.CaliCondition.ReadTxPower()
            self.Common.Tx_MuteApi([0,0,0,0])
            

            Power[4].append(PowerX)
            Power[5].append(PowerY)
            Power[6].append(CDMPower)
            apc.service = 1

            if TestDone == 1:
                break
        
        if Path != None:
            DataFile = open(Path+"TestData.csv",'a')
            DataFile.write("PowerBalance_VS_Freq\n")
            DataFile.write("{},{},{},{},{},{},{},{},{}\n".format('Freq','SOACurrent','PowerXI','PowerXQ','PowerYI','PowerYQ','PowerX','PowerY','PowerCDM'))
            DataFile.flush()
            for i in range(len(FreqList)):
                DataFile.write("{},{},{},{},{},{},{},{},{}\n".format(FreqList[i],SOACurrent[i],Power[0][i],Power[1][i],Power[2][i],Power[3][i],Power[4][i],Power[5][i],Power[6][i]))
            DataFile.flush()
            DataFile.close()

    def TxDriverGainSweep(self, DriverGainInitList, OSNRInitList, CaseTempSet = None):  
        ddm = DDM(self.b)
        self.Common.ModuleOSNRSet(OSNRInit,0.1)
        [GainIndexList,Step] = DriverGainInitList
        [OSNRInit,BerTHInit,TarRxPower] = OSNRInitList

        GainDefaultList = [85,85,85,79]
        GainSetList = [(x + GainIndexList[0] * Step) for x in GainDefaultList]
        self.Common.SetDrvGain(GainSetList)
        time.sleep(20)

        OSNRToleranceList = []
        BerTHList = []
        TxPowerReal = [] 
        PowerComsumption = []
        DSP_LRX_Temp = []
        CaseTemp = []

        for GainIndex in GainIndexList:
            if CaseTempSet != None:
                self.Common.ModuleCaseTempSet(CaseTempSet, 2)
            print('DrvGainSweep Index:',GainIndex)
            GainSetList = [(x + GainIndex * Step) for x in GainDefaultList]
            self.Common.SetDrvGain(GainSetList)
            time.sleep(10)
            TxPowerReal.append(self.CaliCondition.ReadTxPower())
            [OSNRTolerance, BerTH] = self.OSNRToleranceTest(OSNRInit, BerTHInit, TarRxPower)
            self.Common.ModuleOSNRSet(OSNRInit,0.1)
            OSNRToleranceList.append(OSNRTolerance)
            BerTHList.append(BerTH)
            PowerComsumption.append(self.b.cfppwr)
            DSP_LRX_Temp.append(ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0)
            CaseTemp.append(ddm.case_temp)

        self.Common.SetDrvGain(GainDefaultList)
        time.sleep(5)
        Data = [PowerComsumption,DSP_LRX_Temp,CaseTemp]
        return [TxPowerReal,OSNRToleranceList,BerTHList,Data]
    
    def aCDMSOACurrent_OSNR_Sweep(self, Path, FreqList, OSNRFreqList, SOACurrentList, DriverGainInitList, OSNRInitList, CaseTempSet = None):        
        apc = APC(self.b)
        ddm = DDM(self.b)

        VOADAC = Aout(self.b,'TX_VOA_DAC')
        SOADAC = Aout(self.b,'SOA_DAC')

        DriverIndexLen = len(DriverGainInitList[0])
        for FreqSet in FreqList:
            DriverGainList = DriverGainInitList

            TimePoint = time.time()
            GainDefaultList = [85,85,85,79]
            self.Common.SetDrvGain(GainDefaultList)
            self.Common.SetModuleFreq(FreqSet)
            self.CaliCondition.InstrumentInit(FreqSet, 1)
            time.sleep(30)
            self.CaliCondition.SetASEVOA(1)
            self.Common.ModuleRxPowerSet(-10, 0.1)
            LockSta = self.Common.CheckModuleLocked()
            if LockSta == 0:
                print('Module not locked!!')
                return 0

            apc.service = 0
            time.sleep(1)
            VOADAC.aval = 0
            time.sleep(1)
            
            for CurrentSet in SOACurrentList:
                print('Current set:',CurrentSet)
                SOADAC.aval = CurrentSet/1000
                self.CaliCondition.SetASEVOA(1)
                self.Common.ModuleRxPowerSet(-10, 0.1)
                time.sleep(30)
                if CaseTempSet != None:
                    self.Common.ModuleCaseTempSet(CaseTempSet, 2)
                
                if FreqSet in OSNRFreqList:                    
                    [TxPowerRealList,OSNRToleranceList,BerTHList,Data] = self.TxDriverGainSweep(DriverGainInitList, OSNRInitList, CaseTempSet)
                else:                                    
                    Tmp = ['-'] * DriverIndexLen
                    OSNRToleranceList, BerTHList = Tmp,Tmp                    
                    TxPowerRealList = [self.CaliCondition.ReadTxPower()] * DriverIndexLen
                    Data = [[], [], []]
                    Data[0] = [self.b.cfppwr] * DriverIndexLen
                    Data[1] = [ctypes.c_int16(self.b.mdio_read(0x904c)).value / 256.0] * DriverIndexLen
                    Data[2] = [ddm.case_temp] * DriverIndexLen

                self.Common.Tx_MuteApi([0,0,1,1])
                time.sleep(2)
                PowerX = (self.CaliCondition.ReadTxPower())
                self.Common.Tx_MuteApi([1,1,0,0])
                time.sleep(2)
                PowerY = (self.CaliCondition.ReadTxPower())
                self.Common.Tx_MuteApi([0,0,0,0])
                time.sleep(2)
                if Path != None:
                    DataFile = open(Path+"TestData.csv",'a')
                    DataFile.write("aCDMSOACurrent_OSNR_Sweep\n")
                    DataFile.write("{},{}\n".format('FreqSet',FreqSet))
                    DataFile.write("{},{},{}\n".format('','SOACurrent',CurrentSet))
                    DataFile.write("{},{},{},{},{},{},{},{},{},{},{},{}\n".format('','','GainIndex','TxPower','PowerX','PowerY','PDL','OSNRTolerance','BerTH','PowerComsumption','DspTemp','CaseTemp'))                    
                    for i in range(len(DriverGainInitList[0])):
                        DataFile.write("{},{},{},{},{},{},{},{},{},{},{},{}\n".format('','',DriverGainInitList[0][i], 
                                                                                            TxPowerRealList[i],
                                                                                            PowerX,
                                                                                            PowerY,
                                                                                            PowerX - PowerY,
                                                                                            OSNRToleranceList[i], 
                                                                                            BerTHList[i],
                                                                                            Data[0][i],
                                                                                            Data[1][i],
                                                                                            Data[2][i]))
                    DataFile.write("{},{}\n".format('TimeCose',time.time() - TimePoint))
                    DataFile.flush()
                    DataFile.close()                             
        


    

    
    




    
