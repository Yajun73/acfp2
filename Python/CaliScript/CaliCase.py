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

from Common import COMMON
from CaliCondition import CALICONDITION


class CALICASE:
    def __init__(self, broker):
        self.b = broker
        self.Common = COMMON(self.b)
        self.CaliCondition = CALICONDITION()

    def curvefit(self,x,y,order):
        coeff = np.polyfit(x,y,order)
        return coeff

    def Threshold(self,In,Max,Min):
        out = 0
        if In > Max:
            out = Max
        elif In < Min:
            out = Min
        else:
            out = In
        return out
    

    def BerDeleteVal(self,BerList,SetList):
        BerNew = []
        SetListNew = []
        for i in range(len(BerList)):
            if BerList[i] != 1:
                BerNew.append(BerList[i])
                SetListNew.append(SetList[i])
        BerNew = np.array(BerNew)
        SetListNew = np.array(SetListNew)
        return [BerNew,SetListNew]

    def Tx_VOA_Sweep(self):
        apc = APC(self.b)
        VOADAC = Aout(self.b,'TX_VOA_DAC')
        apc.service = 0
        for i in range(36):
            VOASet = i * 0.2
            VOADAC.aval = VOASet
            time.sleep(1)
            TxPowerMon = self.CaliCondition.ReadTxPower()
            print(round(VOASet,3),round(TxPowerMon,3),sep = '\t')

        apc.service = 1

    
    def Tx_PowerFit(self,Path,VOASetList):
        print('PowerOutputCali')

        apc = APC(self.b)
        VOADAC = Aout(self.b,'TX_VOA_DAC')
        PDADC = Ain(self.b,'TX_MPD_DC_ADC')

        apc.service = 0
        time.sleep(1)
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("PowerOutputCaliData\n")
            DataFile.write("{},{}\n".format('PowerADC','PowerMon'))
            DataFile.flush()

        PowerADC = []
        PowerFitAdc = []
        PowerFitMon = []

        i = 0
        for VOASet in VOASetList:
            VOADAC.aval = VOASet
            time.sleep(1)
            PowerPD = PDADC.dval
            TxPowerMon = self.CaliCondition.ReadTxPower()
            PowerADC.append(PowerPD)

            if Path != None:
                DataFile.write("{},{}\n".format(PowerPD, TxPowerMon))
                DataFile.flush()

            if TxPowerMon > -15:
                PowerFitAdc.append(PowerPD)
                PowerFitMon.append(TxPowerMon)
            
            i = i + 1
        
        apc.service = 1

        [k,b] = self.curvefit(PowerFitAdc, PowerFitMon, 1)
        VOAAttList = []
        for i in range(len(VOASetList)):
            PowerFit = k * PowerADC[i] + b
            if i == 0 :
                PowerFitMax = PowerFit
            VOAAttList.append(PowerFit - PowerFitMax)

        if Path != None:
            DataFile.write("CaliData:,")            
            DataFile.write("{},{}\n".format(k,b))
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()
        
        return [[k,b],[VOAAttList]]
    
    def Rx_PowerFit(self, Path):
        print('PowerInputCali')
        PDADC = Ain(self.b,'RX_MPD_ADC')
        self.CaliCondition.SetASEVOASwitch(0)
        self.ModuleRxPowerSet(1,0.5)
        VOA_Init = self.CaliCondition.GetRxVOA()
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("PowerInputCali\n")
            DataFile.write("{},{}\n".format('PowerADC','PowerMon'))
            DataFile.flush()
        
        PowerMon = []
        PowerADC = []

        for i in range(6):
            VOA_set = VOA_Init + 6 * i
            self.CaliCondition.SetRxVOA(VOA_set)
            PowerADC.append(PDADC.dval)
            PowerMon.append(self.CaliCondition.ReadRxPower())
            if Path != None:
                DataFile.write("{},{}\n".format(PowerADC[i],PowerMon[i]))
                DataFile.flush()

        [k,b] = self.curvefit(PowerADC,PowerMon,1)
        
        if Path != None:
            DataFile.write("CaliData:,")            
            DataFile.write("{},{}\n".format(k,b))
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close() 
        
        self.CaliCondition.SetASEVOASwitch(1)
        return [k,b]

    def PowerSignalCali(self,Path = None,GcLimit = [0.4,2.2]):   
        b = self.b
        
        GAList = [Ain(self.b,'GA_XI'), Ain(self.b,'GA_XQ'), Ain(self.b,'GA_YI'), Ain(self.b,'GA_YQ')]

        self.CaliCondition.SetASEVOASwitch(0)
        print('PowerSignalCali')
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("PowerSignalCali\n")
            DataFile.write("{},{}\n".format('PowerADC','PowerMon'))

        self.ModuleRxPowerSet(1,0.5)
        VOAInit = self.CaliCondition.GetRxVOA()
        PowerMon = []
        PowerADC = []
        for i in range(45):
            print('Times:',i)
            VOASet = VOAInit + i * 1
            self.CaliCondition.SetRxVOA(VOASet)
            RxPower = self.CaliCondition.ReadRxPower()
            Adc = 0
            for lane in range(4):
                Adc = Adc + GAList[lane].aval
                time.sleep(0.5)
            Adc = Adc / 4

            if Adc > GcLimit[1] or RxPower < -33:
                break  
            
            if Adc > GcLimit[0] and Adc < GcLimit[1]:
                PowerADC.append(Adc)                
                PowerMon.append(RxPower)
                if Path != None:
                    DataFile.write("{},{}\n".format(Adc,RxPower))
                    DataFile.flush()
            
             
            
            if  i == 11:
                PIRecord = self.Rx_PIRecord(2)
    
        coeff = self.curvefit(PowerADC,PowerMon,6)

        if Path != None:
            DataFile.write("CaliData:,")        
            for i in range(len(coeff)):
                DataFile.write("{},".format(coeff[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close() 
        self.CaliCondition.SetASEVOASwitch(1)
        return [list(coeff),PIRecord]

    def Rx_VOAInit(self):
        print('RxVOAInit')
        VOADAC = Aout(self.b, 'RX_VOA_DAC')

        RxVOAVolList = np.arange(4.0,3.0,-0.1)

        PowerMax = 2.5
        for i in range(len(RxVOAVolList)):
            VOADAC.aval = RxVOAVolList[i]
            time.sleep(2)
            RxSignalPwr = self.Common.GetGAAvg()   
            print(round(RxVOAVolList[i],3), round(RxSignalPwr,3),sep = '\t')         
            if RxSignalPwr < PowerMax:
                PowerMax = RxSignalPwr
                PowerMaxIndex = i
        print('VOAMin',RxVOAVolList[PowerMaxIndex])
        VOADAC.aval = RxVOAVolList[PowerMaxIndex]


    def Rx_VOASweep(self, Path = None, SiopCoeff = None):
        print('RxVOALoopSweep')

        VOADAC = Aout(self.b, 'RX_VOA_DAC')

        if Path != None: 
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("RxVOALoopSweep\n")
            DataFile.write("{},{}\n".format('RxVOADac','SiopDDM'))
        
        self.CaliCondition.SetASEVOASwitch(0)
        self.ModuleRxPowerSet(-8,0.5)

        PowerMax = -40    
        RxVOAVolList = np.arange(4.0,0.5,-0.1)
        SiopList = []
        
        CaliAttList = np.zeros(7)
        CaliVolList = np.zeros(7)
        
        VOADAC.aval = RxVOAVolList[0]
        time.sleep(2)
        RxSignalPwrInit = self.Common.GetSiopDDM(SiopCoeff)
        for i in range(len(RxVOAVolList)):
            VOADAC.aval = RxVOAVolList[i]
            time.sleep(2)
            RxSignalPwr = self.Common.GetSiopDDM(SiopCoeff)
            if RxSignalPwr < -40 or RxSignalPwr > 0:
                continue
            
            if RxSignalPwr > PowerMax:
                PowerMax = RxSignalPwr
                PowerMaxIndex = i
                
            if (RxSignalPwr - RxSignalPwrInit) <  - 4 or (PowerMax - RxSignalPwr) > 18:
                break
            
            SiopList.append(RxSignalPwr)
            RxSignalPwrInit = RxSignalPwr
            print("%2.2f\t%.5f"%(RxVOAVolList[i],RxSignalPwr))
            if Path != None:
                DataFile.write("{},{}\n".format(RxVOAVolList[i],RxSignalPwr))
            
        VOADAC.aval = RxVOAVolList[PowerMaxIndex]

        Index = 0
        for i in range(7):
            Index = PowerMaxIndex + 4 * i
            if Index >= len(SiopList):
                Index = len(SiopList) - 1

            CaliAttList[6 - i] = PowerMax - SiopList[Index]
            CaliVolList[6 - i] = RxVOAVolList[Index]
        
        self.CaliCondition.SetASEVOASwitch(1)
        
        if Path != None:
            DataFile.write("CaliData:,")        
            for i in range(len(CaliAttList)):
                DataFile.write("{},".format(CaliAttList[i]))
                DataFile.flush()
            DataFile.write("\n")

            for i in range(len(CaliAttList)):
                DataFile.write("{},".format(CaliVolList[i]))
                DataFile.flush()
            DataFile.write("\n")
        
            DataFile.flush()
            DataFile.close()
        return [CaliAttList,CaliVolList]


    def ModulePowerOutputSet(self,Tar,offset):
        Flag = 0
        TxPowerRead = self.CaliCondition.ReadTxPower()
        if abs(Tar - TxPowerRead) < offset:
            Flag = 1
        else:
            i = 0
            PowerSetRegVal = int(Tar*100) & 0xFFFF
            self.b.mdio_write(0xb410,PowerSetRegVal)
            time.sleep(4)
            TxPowerRead = self.CaliCondition.ReadTxPower()
            if abs(Tar - TxPowerRead) < offset:
                Flag = 1
            else:
                TarInit = Tar
                while(i < 20):
                    if TxPowerRead > Tar:
                        Step = -offset
                    else:
                        Step = offset
                    NewTar = TarInit + Step
                    PowerSetRegVal = int(NewTar * 100) & 0xFFFF
                    self.b.mdio_write(0xb410,PowerSetRegVal)
                    time.sleep(4)
                    TxPowerRead = self.CaliCondition.ReadTxPower()
                    # print(TxPowerRead,Tar)
                    if abs(TxPowerRead - Tar) < offset:
                        Flag = 1
                        break
                    else:
                        i = i + 1
                        TarInit = NewTar
        if Flag == 0:
            print('Output Power Set Fail!')
        else:
            print('Output Power Set Success!') 
        return TxPowerRead

    def ModuleRxPowerSet(self,Tar,offset):
        self.CaliCondition.SetRxVOASwitch(1)
        
        RxPowerRead = self.CaliCondition.ReadRxPower()
        if abs(Tar - RxPowerRead) < offset:
            SetFlag = 1
        else:
            self.CaliCondition.SetRxVOA(20)
            RxVOAInit = self.CaliCondition.GetRxVOA()
            RxPowerInit = self.CaliCondition.ReadRxPower()
            VOASetTheta = Tar - RxPowerInit
            VOASet = RxVOAInit - VOASetTheta
            self.CaliCondition.SetRxVOA(VOASet)
            RxPowerRead = self.CaliCondition.ReadRxPower()
            k = -(RxPowerRead - RxPowerInit)/ VOASetTheta
            b = RxPowerRead - k * VOASet
            i = 0
            while(i < 20):
                ATTSet_1 = round((Tar - b)/k ,3)
                self.CaliCondition.SetRxVOA(ATTSet_1)
                RxPowerRead_1 = self.CaliCondition.ReadRxPower()

                if abs(Tar - RxPowerRead_1) < offset:
                    SetFlag = 1
                    break
                else:
                    k = (RxPowerRead_1 - RxPowerRead)/(ATTSet_1 - VOASet)
                    b = RxPowerRead_1 - k * ATTSet_1
                    i = i + i
                    SetFlag = 0
                    RxPowerRead = RxPowerRead_1
                    VOASet = ATTSet_1
                    
        return self.CaliCondition.ReadRxPower()

    def ModuleOSNRSet(self,Tar,offset):
        SetFlag = 0
        self.CaliCondition.SetASEVOASwitch(1)
        OSNRRead = self.CaliCondition.ReadOSNR()
        if abs(Tar - OSNRRead) < offset:
            SetFlag = 1
        else:
            if self.CaliCondition.GetASEVOA() > 30:
                self.CaliCondition.SetASEVOA(20)

            ASEVOAInit = self.CaliCondition.GetASEVOA()
            OSNRInit = self.CaliCondition.ReadOSNR()
            VOAAttTheta = Tar - OSNRInit
            ASEVOASet = ASEVOAInit + VOAAttTheta
            self.CaliCondition.SetASEVOA(ASEVOASet)
            OSNRRead = self.CaliCondition.ReadOSNR()
            
            k = (OSNRRead - OSNRInit)/ VOAAttTheta
            b = OSNRRead - k * ASEVOASet
            i = 0
            while(i < 20):
                ATTSet_1 = round((Tar - b)/k ,3)
                self.CaliCondition.SetASEVOA(ATTSet_1)
                OSNRRead_1 = self.CaliCondition.ReadOSNR()
##                print(ATTSet_1,OSNRRead_1)
                if abs(Tar - OSNRRead_1) < offset:
                    SetFlag = 1
                    break
                else:
                    k = (OSNRRead_1 - OSNRRead)/(ATTSet_1 - ASEVOASet)
                    b = OSNRRead_1 - k * ATTSet_1
                    i = i + i
                    SetFlag = 0
                    OSNRRead = OSNRRead_1
                    ASEVOASet = ATTSet_1
                    
        if SetFlag == 0:
            print('OSNR Set Fail!')
        else:
            print('OSNR Set Success!')
        return self.CaliCondition.ReadOSNR()


    def VGAInit(self):
        b = self.b
        apc = APC(b)
        VOADAC = Aout(b,'TX_VOA_DAC')
        VGADAC = Aout(b,'ABC_VGA_R')
        PDADC = Ain(b,'MZ_MPD_DC_ADC')
        
        apc.service = 0
        VOADAC.aval = 0
        time.sleep(2)
        CDMPower = self.CaliCondition.ReadTxPower()
        CDMPowerADC = PDADC.aval
        PD_RES = CDMPowerADC/12/(10**(CDMPower/10))*1e3
        VGASet = round(50/PD_RES)
        b.mdio_write(0xd44b, round(392.157 * VGASet))
        apc.service = 1
    
    def VGA_GetParentDemod(self,Cycle):
        b = self.b
        abc = ABC(b)

        HeaterDac = [Aout(b,'PH_XP_DAC'),Aout(b,'PH_YP_DAC')]
        HeaterChan = [0, 3]

        DacInit = [HeaterDac[0].aval, HeaterDac[1].aval]
        
        DemodValList = []
        for lane in range(2):
            HeaterDac[lane].aval = DacInit[lane] + 0.05
            time.sleep(0.5)
            for i in range(Cycle):
                DemodValList.append(abs(abc.curr_demod(HeaterChan[lane])))  
                time.sleep(0.2)      
            HeaterDac[lane].aval = DacInit[lane] - 0.05
            time.sleep(0.5)
            for i in range(Cycle):
                DemodValList.append(abs(abc.curr_demod(HeaterChan[lane])))
                time.sleep(0.2)     
            HeaterDac[lane].aval = DacInit[lane]

        return sum(DemodValList)/20

    def VGAOptimize(self, Path, DemodTar, DemodOffset):
        b = self.b
        abc = ABC(b)

        abc.enDacSet = 0
        
        VgaVal = b.mdio_read(0xd44b)

        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')

        for i in range(50):            
            CurrDemod = self.VGA_GetParentDemod(4)
            print('VGASet:%d\t Demod:%f'%(VgaVal,CurrDemod))

            if abs(DemodTar - CurrDemod) < DemodOffset:
                break
            else:
                if CurrDemod > DemodTar:
                    Step = -392.157
                else:
                    Step = 392.157

                VgaVal = round(Step + VgaVal + 10)
                if VgaVal < 0:
                    VgaVal = 0
                    i = 50
                if VgaVal > 19000:
                    VgaVal = 19000
                    i = 50

                b.mdio_write(0xd44b, VgaVal)
                time.sleep(1)
                
                if Path != None:
                    DataFile.write("{},{}\n".format(VgaVal,CurrDemod))
                    DataFile.flush()                    

        abc.enDacSet = 1
        return VgaVal       
    
    def TX_HighSrPreEmphasis(self,PreEmp):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        print("Tx PreEmphasis")     
        coeffs_temp = PreEmp[0:(len(PreEmp)-1)] + PreEmp[::-1]
        coeff = [0]*(30-len(PreEmp)) + coeffs_temp + [0]*(31-len(PreEmp))
        coeffs = [x&0xFF for x in coeff]
        print(coeffs)
        for i in range(4):
            ca.SetLineEgressHighSrPreEmphasis(lane = i,coefficients = coeffs,enable = 1)

    def TX_LowSrFilterCoeff(self,coeffInit):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        print('TX LowSrFilterCoeff')
        coeff = [x&0x1FF for x in coeffInit]
        ca.SetLineEgressLowSrFilterCoefficients(0,coeff)
        ca.SetLineEgressLowSrFilterCoefficients(1,coeff)
        ca.SetLineEgressLowSrFilterCoefficients(2,coeff)
        ca.SetLineEgressLowSrFilterCoefficients(3,coeff)
        return coeffInit

    def Tx_Mute(self,MuteList):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        if (b.mdio_read(0x900b)>>10 & 0x3) == 1:
            MuteDspAmpSet = 0
            unMuteDspAmpSet = 0xffff
            DspApi = ca.SetLineEgressHighSrLaneAmplitude
        else:
            MuteDspAmpSet = 0xffff
            unMuteDspAmpSet = 0
            DspApi = ca.SetLineEgressLowSrLaneAttenuation
            
        for lane in range(4):
            if MuteList[3 - lane] == 0:
                DspApi(lane,unMuteDspAmpSet)
            else:
                DspApi(lane,MuteDspAmpSet)        
            

    def Tx_DriverPKDTarSet(self,Tar,DacSetInit,offset,StepInit):
        b = self.b
        DriverSpi = DriverSPI(b)
        print("Tx DriverPKD TargetSet")
        CaliData = []
        Sta = [0,0,0,0]
        for lane in range(4):
            print('chan:',lane)
            pkd_0 = DriverSpi.peak_detector(lane)
            if abs(pkd_0 - Tar) <= offset:
                CaliData.append(DriverSpi.gain_get(lane))
                Sta[lane] = 1
                continue
            else:
                DacSet = DacSetInit
                DriverSpi.gain_set(lane,DacSet)
                time.sleep(2)
                pkd_0 = DriverSpi.peak_detector(lane)
                print(DacSet,pkd_0)
                if pkd_0 > Tar:
                    Step = -StepInit
                else:
                    Step = StepInit
                i = 0
                while(i < 20):
                    i = i + 1
                    DacSet = DacSet + Step
                    if DacSet > 400:
                        Sta[lane] = 0
                        break
                    if DacSet < 25:
                        DacSet = 25
                    
                    DriverSpi.gain_set(lane,DacSet)                
                    time.sleep(1)
                    pkd_1 = DriverSpi.peak_detector(lane)
                    print(DacSet,pkd_1)
                    if abs(pkd_1 - Tar) <= offset:
                        CaliData.append(DacSet)
                        Sta[lane] = 1
                        break
                    else:
                        k = (pkd_1 - pkd_0)/Step
                        b = pkd_1 - k * DacSet
                        try:
                            DacCalc = (Tar - b)/k
                        except:
                            DacCalc = StepInit
                        Step = int(DacCalc - DacSet)
                    pkd_0 = pkd_1
        return Sta

    def Tx_DriverGainSweep(self,Path = None,scope = 20, Step = 4):
        b = self.b
        cdm = DriverSPI(b)
        TimeWait = 2
        
        print("Tx DriverGain Sweep")
        print('Driver:',cdm.vendor)
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("DriverType:"+cdm.vendor+"\n")
            DataFile.write("Tx_DriverGainSweepData\n") 
            DataFile.flush()            
     
        CaliData = []
        
        for lane in range(4):
            print("chan:",lane)
            skew_mid = cdm.gain_get(lane)
            
            if skew_mid-scope < 20:
                Daclist = np.arange(20,skew_mid+scope,Step)
            else:
                Daclist = np.arange(skew_mid-scope,skew_mid+scope,Step)
                
            cdm.gain_set(lane,Daclist[0])
            time.sleep(TimeWait*2)
            if Path != None:
                DataFile.write(str(lane)+",Ber\n")
                
            ber = np.zeros(len(Daclist))
            for i in range(len(Daclist)):
                cdm.gain_set(lane,Daclist[i])
                time.sleep(TimeWait)
                ber[i] = self.Common.GetFecBer()
                print("%3d\t%.5f"%(Daclist[i],ber[i]))
                
                if Path != None:
                    DataFile.write("{},{}\n".format(Daclist[i],ber[i]))
                    DataFile.flush()

            [BerNew,DaclistNew] = self.BerDeleteVal(ber,Daclist)

            coeff = self.curvefit(DaclistNew,np.log10(BerNew),2)        
            Dac_cali = round(-coeff[1]/2/coeff[0])
            Dac_cali = self.Threshold(Dac_cali,max(Daclist),min(Daclist))
            cdm.gain_set(lane,int(Dac_cali))
            CaliData.append(Dac_cali)        

        if Path != None:
            DataFile.write("CaliData:,")            
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()    
        return CaliData
    
    def Tx_CdmPowerAdjust(self,Path,DrvGainStep,CdmPowerTar):
        b = self.b
        cdm = DriverSPI(b)
        apc = APC(b)
        VOADAC = Aout(b,'TX_VOA_DAC')
        SOADAC = Aout(b,'SOA_DAC')
        
        apc.service = 0
        VOADAC.aval = 0
        print('Tx_CDMPowerAdjust')
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("{}".format('Tx_CDMPowerAdjust'))

        DrvGainInit = self.Tx_DriverGainRecord(1)
        SOASet = round(SOADAC.aval,3)
        SOAStep = 0.02
        SOAFlag = 0
        TarPowerOffset = 0.5
        for Cycle in range(10): 
            TxPower = self.CaliCondition.ReadTxPower()
            if CdmPowerTar < TxPower < TarPowerOffset + CdmPowerTar:
                SOAFlag = 0
                break
            else:
                if TxPower > CdmPowerTar: 
                    SOAFlag = -1
                else:
                    SOAFlag = 1
            
            SOASet = SOASet + SOAStep * SOAFlag            
            
            if SOASet < 0.2:
                SOASet = 0.2
                SOADAC.aval = SOASet
                break            
            elif SOASet > 0.38:
                SOASet = 0.4
                SOADAC.aval = SOASet
                for i in range(12):
                    DrvGainSet = [(x + i * DrvGainStep + DrvGainStep) for x in DrvGainInit]
                    for lane in range(4):
                        cdm.gain_set(lane, DrvGainSet[lane])
                    time.sleep(2)
                    TxPower = self.CaliCondition.ReadTxPower()
                    if Path != None:
                        DataFile.write("{},{},{}".format(SOASet, i, TxPower))
                    print(SOASet,i,TxPower)
                    if CdmPowerTar < TxPower < TarPowerOffset + CdmPowerTar:
                        SOAFlag = 0
                        break 
                    else:
                        print('Tx Power Target Error, Please check!!!')
                        break
            else:
                SOADAC.aval = SOASet

            print(SOASet,TxPower)

        apc.service = 1
        return [self.Tx_DriverGainRecord(1),self.Tx_DriverPeakingRecord(1), round(SOASet*1000)]
    
    def Tx_HeaterDacRecord(self):
        b = self.b
        HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                        Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]
        HeaterList = []
        for lane in range(6):
            HeaterList.append(round(HeaterDacList[lane].aval,3))
        
        return HeaterList
        
    def Tx_DriverPeakingRecord(self, cycle = 1):
        b = self.b
        cdm = DriverSPI(b)
        
        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + cdm.peak_detector(lane)
            Peaking = round(Peaking / cycle)
            PeakingList.append(Peaking)
        return PeakingList
    
    def Tx_DriverGainRecord(self,cycle = 1):
        b = self.b
        cdm = DriverSPI(b)
        
        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + cdm.gain_get(lane)
            Peaking = round(Peaking / cycle)
            PeakingList.append(Peaking)
        return PeakingList
    
    def Rx_PIRecord(self,cycle = 1):
        b = self.b
        
        PIAdcList = [Ain(b,'PI_XI'), Ain(b,'PI_XQ'), Ain(b,'PI_YI'), Ain(b, 'PI_YQ')]

        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + PIAdcList[lane].aval
            Peaking = round(Peaking / cycle,4)
            PeakingList.append(Peaking)
        return PeakingList

    def Tx_SkewSweep(self,Path = None, SkewInit = [0,0,0,0], scope = 0.1, step = 0.02):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)

        print("Tx Skew Sweep")
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("Tx_SkewSweepData\n")
        
        SkewCaliData = [0]
        Index = 0

        TransceiverModeRegVal = b.mdio_read(0x900b)
        
        if (TransceiverModeRegVal>>10)&3 == 1:
            ApiSetName = ca.SetLineEgressHighSrLaneSkew
            Index = 192
        else:
            ApiSetName = ca.SetLineEgressLowSrLaneSkew
            Index = 512
            
        for lane in range(1,4):
            print("lane:",lane)
            skew_mid = SkewInit[lane]/Index
            skewlist = np.arange(skew_mid - scope,skew_mid + scope + step,step)
            if Index == 192:
                ApiSetName(lane,int(skewlist[0]*Index))
            else:
                ApiSetName(lane,int(skewlist[0]*Index),0)
            time.sleep(5)
            
            if Path != None:
                DataFile.write(str(lane)+"_skew,Ber\n")
                DataFile.flush()
                
            ber = np.zeros(len(skewlist))
            for i in range(len(skewlist)):
                if Index == 192:
                    ApiSetName(lane,int(skewlist[i]*Index))
                else:
                    ApiSetName(lane,int(skewlist[i]*Index),0)
                time.sleep(2)
                ber[i] = self.Common.GetFecBer()
                print("%.2f\t%.5f"%(skewlist[i],ber[i]))
                
                if Path != None:
                    DataFile.write("{},{}\n".format(skewlist[i],ber[i]))
                    DataFile.flush()

            [ber,skewlist] = self.BerDeleteVal(ber,skewlist)
                    
            coeff = self.curvefit(skewlist,np.log10(ber),2)
            
            skew_cali = round(-coeff[1]/2/coeff[0],3)
            skew_cali = self.Threshold(skew_cali,max(skewlist),min(skewlist))
            if Index == 192:
                ApiSetName(lane,int(skew_cali*Index))
            else:
                ApiSetName(lane,int(skew_cali*Index),0)
            SkewCaliData.append(round(skew_cali*Index))

        if Path != None:
            DataFile.write("CaliData:,")            
            for i in range(len(SkewCaliData)):
                DataFile.write("{},".format(int(SkewCaliData[i])))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close()           
        return SkewCaliData

    
        
            

    def RX_AgcConfig(self,ref,Enable):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        gain = 256
        s_max = 511
        s_min = 0

        if Enable == 0:
            ref = ca.GetLineIngressAgcConfig(0)['signal_reference']
            
        ca.SetLineIngressAgcConfig(0,ref,gain,s_max,s_min,Enable)
        ca.SetLineIngressAgcConfig(1,ref,gain,s_max,s_min,Enable)
        ca.SetLineIngressAgcConfig(2,ref,gain,s_max,s_min,Enable)
        ca.SetLineIngressAgcConfig(3,ref,gain,s_max,s_min,Enable)

    def Rx_TIAOAInit(self,AgcRef = 28,DspAmpTar = None):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        print("Rx TIAOA Sweep")
        CaliData = []

        OADacList = [Aout(b,'OA_XI'), Aout(b,'OA_XQ'), Aout(b,'OA_YI'), Aout(b, 'OA_YQ')]
        DspAmpList = ['amplitude_vq','amplitude_vi','amplitude_hq','amplitude_hi']

        if DspAmpTar != None:
            self.RX_AgcConfig(AgcRef,0)
            time.sleep(2)
            for lane in range(4):
                print("lane:",lane)
                OADacInit = OADacList[lane].aval
                DspAmpInit = ca.GetLineIngressAgcStatus()[DspAmpList[lane]]/2**15

                if abs(DspAmpTar - DspAmpInit) < 0.002:
                    Dac_cali = OADacInit
                else:
                    if DspAmpInit > DspAmpTar:
                        Step = -0.05
                    else:
                        Step = 0.05
                    i = 0
                    while(i < 20):
                        OADacSet = OADacInit + Step
                        OADacList[lane].aval = OADacSet
                        time.sleep(3)
                        DspAmpRead = ca.GetLineIngressAgcStatus()[DspAmpList[lane]]/2**15
                        # print(OADacSet,DspAmpRead)
                        if abs(DspAmpTar - DspAmpRead) < 0.002:
                            Dac_cali = OADacSet
                            break
                        else:
                            i = i + 1
                            k = (DspAmpRead - DspAmpInit)/(OADacSet - OADacInit)
                            b = DspAmpRead - k * OADacSet
                            DacCalc = (DspAmpTar - b )/k
                            Step = DacCalc - OADacSet
                            if abs(Step) > 0.2:
                                Step = np.sign(Step)*0.2
                        DspAmpInit = DspAmpRead
                        OADacInit = OADacSet
                CaliData.append(Dac_cali)            

        self.RX_AgcConfig(AgcRef,1)
        return CaliData

    def Rx_TIAOASweep(self,Path = None,Mid = 0.75,scope = 0.1,Step = 0.02):
        b = self.b
        print("Rx TIAOA Sweep")
        CaliData = []
        OADacList = [Aout(b,'OA_XI'), Aout(b,'OA_XQ'), Aout(b,'OA_YI'), Aout(b, 'OA_YQ')]

        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("Rx_TIAOASweepData\n")
            DataFile.flush()
            
        for lane in range(4):
            print("lane:",lane)
            if Mid == None:
                skew_mid = OADacList[lane].aval
            else:
                skew_mid = Mid
                
            Daclist = np.arange(skew_mid - scope,skew_mid + scope + Step, Step)
            OADacList[lane].aval = Daclist[0]
            time.sleep(5)        
                
            ber = np.zeros(len(Daclist))
            for i in range(len(Daclist)):
                OADacList[lane].aval = Daclist[i]
                time.sleep(2)
                ber[i] = self.Common.GetFecBer()                
                print("%1.3f\t%.5f"%(Daclist[i],ber[i]))
                
                if Path != None:
                    DataFile.write("{},{},{}\n".format(lane,Daclist[i],ber[i]))
                    DataFile.flush()

            [ber,Daclist] = self.BerDeleteVal(ber,Daclist)            
                
            coeff = self.curvefit(Daclist,np.log10(ber),2)
            Dac_cali = round(-coeff[1]/2/coeff[0],4)
            Dac_cali = self.Threshold(Dac_cali,max(Daclist),min(Daclist))
            OADacList[lane].aval = Dac_cali
            CaliData.append(round(Dac_cali,3))

        if Path != None:
            DataFile.write("CaliData:,")            
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close() 
        return CaliData

    def Rx_SkewSweep(self,Path = None,SkewInit = [0,0],scope = 8):
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)
        
        print("Rx Skew Sweep")
        CaliData = []
        if Path != None:
            DataFile = open(Path+"SweepData.csv",'a')
            DataFile.write("Rx_SkewSweepData\n")
            DataFile.flush()
            
        for lane in range(2):
            print("lane:",lane)
            skew_mid = SkewInit[lane]
            skewlist = np.arange(skew_mid-scope,skew_mid+scope + 1,1)
            ca.SetLineIngressSkew(lane,skewlist[0])
            time.sleep(5)
            if Path != None:
                DataFile.write(str(lane)+"_skew,Ber\n")
            ber = np.zeros(len(skewlist))
            for i in range(len(skewlist)):
                dsp.SetLineIngressSkew(lane,skewlist[i])
                time.sleep(2)
                ber[i] = self.Common.GetFecBer()
                print("%d\t%.5f"%(skewlist[i],ber[i]))
                if Path != None:
                    DataFile.write("{},{}\n".format(skewlist[i],ber[i]))
                    DataFile.flush()
                
            [ber,skewlist] = self.BerDeleteVal(ber,skewlist)
            coeff = self.curvefit(skewlist,np.log10(ber),2)
            skew_cali = round(-coeff[1]/2/coeff[0])
            skew_cali = self.Threshold(skew_cali,max(skewlist),min(skewlist))
            ca.SetLineIngressSkew(lane,int(skew_cali))
            CaliData.append(skew_cali)

        if Path != None:
            DataFile.write("CaliData:,")            
            for i in range(len(CaliData)):
                DataFile.write("{},".format(CaliData[i]))
                DataFile.flush()
            DataFile.write("\n")
            DataFile.flush()
            DataFile.close() 
        return CaliData
    




    
