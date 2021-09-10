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


class CALICASE:
    def __init__(self, broker):
        self.b = broker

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

    def GerFecBer(self):
        b = self.b
        dsp = Canopus(b)
##        Reg = (Ser.mdio_read(0x9050)<<16) | Ser.mdio_read(0x9051)
##        return struct.unpack('<f', struct.pack('<I',Reg))[0]
        return dsp.ber()['pre-fec-ber']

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

    def VGAInit(self):
        b = self.b
        apc = APC(b)
        VOADAC = Aout(b,'TX_VOA_DAC')
        VGADAC = Aout(b,'ABC_VGA_R')
        PDADC = Ain(b,'MZ_MPD1_DC_ADC')
        
        apc.service = 0
        VOADAC.aval = 0
        time.sleep(2)
        CDMPower = CaliConditions.ReadTxPower()
        CDMPowerADC = PDADC.aval
        PD_RES = CDMPowerADC/12/(10**(CDMPower/10))*1e3
        VGASet = round(50/PD_RES)
        VGADAC.aval = VGASet

        return VGASet

##    def Tx_PdLineFit(self):
        
    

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
            if abs(pkd_0 - Tar) < offset:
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
                    if DacSet < 40:
                        DacSet = 40
                    
                    DriverSpi.gain_set(lane,DacSet)                
                    time.sleep(1)
                    pkd_1 = DriverSpi.peak_detector(lane)
                    print(DacSet,pkd_1)
                    if abs(pkd_1 - Tar) < offset:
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
            DataFile.write("DriverType:"+cdm.vendor()+"\n")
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
                ber[i] = self.GerFecBer()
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

    def Tx_DriverPeakingRecord(self,cycle = 1):
        b = self.b
        cdm = DriverSPI(b)

        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + cdm.peak_detector(lane)
            Peaking = round(Peaking / cycle)
            PeakingList.append(Peaking)
        return Peaking

    def Rx_PIRecord(self,Cycle):
        b = self.b
        
        PIAdcList = [Aout(b,'PI_XI'), Aout(b,'PI_XQ'), Aout(b,'PI_YI'), Aout(b, 'PI_YQ')]

        PeakingList = []
        for lane in range(4):
            Peaking = 0
            for i in range(cycle):
                Peaking = Peaking + PIAdcList[lane].aval
            Peaking = round(Peaking / cycle)
            PeakingList.append(Peaking)
        return Peaking
        
            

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

                if abs(DspAmpTar - DspAmpInit) < 0.005:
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
                        print(OADacSet,DspAmpRead)
                        if abs(DspAmpTar - DspAmpRead) < 0.005:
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
            
            if Path != None:
                DataFile.write(OADacList[lane] + ",Ber\n")
                
            ber = np.zeros(len(Daclist))
            for i in range(len(Daclist)):
                OADacList[lane].aval = Daclist[i]
                time.sleep(2)
                ber[i] = self.GerFecBer()                
                print("%1.3f\t%.5f"%(Daclist[i],ber[i]))
                
                if Path != None:
                    DataFile.write("{},{}\n".format(Daclist[i],ber[i]))
                    DataFile.flush()

            [ber,Daclist] = self.BerDeleteVal(ber,Daclist)            
                
            coeff = self.curvefit(Daclist,np.log10(ber),2)
            Dac_cali = round(-coeff[1]/2/coeff[0],4)
            Dac_cali = self.Threshold(Dac_cali,max(Daclist),min(Daclist))
            OADacList[lane].aval = Dac_cali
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
    




    
