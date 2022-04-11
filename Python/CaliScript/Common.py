import sys
sys.path.append('..')

import time
import math
import numpy as np

from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.abc import ABC
from chameleon.cdm import DriverSPI
from chameleon.apc import APC
from CaliCondition import CALICONDITION

class COMMON:
    def __init__(self, broker):
        self.b = broker
        self.dsp = Canopus(self.b)
        self.ca = CanopusApi(self.dsp)
        self.abc = ABC(self.b)
        self.cdm = DriverSPI(self.b)
        self.CaliCondition = CALICONDITION()
    
    def Password(self):
        self.b.mdio_write(0xb000,0x8765)
        self.b.mdio_write(0xb001,0x4321)
    
    def LoopSwitch(self,bit,disable):
        Reg = 0xd801
        self.b.mdio_write_bit(Reg, bit, disable)
        return 

    def Disable_RxVOALoop(self):
        self.Password()
        time.sleep(0.5)
        self.LoopSwitch(1, 1)
    
    def Enable_DrvGainCtrl(self, Enable):
        self.cdm.gain_ctrl = Enable

    def Disable_DSPTxSkewCompensation(self):
        DefaultRegVal = []
        RegVal = self.dsp.read_register(0x8F0000F4)
        DefaultRegVal.append(RegVal)
        self.dsp.WriteRegister(0x8F0000F4,RegVal | 0x10000)
        RegVal = self.dsp.read_register(0x8F000188)
        DefaultRegVal.append(RegVal)
        self.dsp.WriteRegister(0x8F000188,RegVal | 0x10000)
        return DefaultRegVal

    def Enable_DSPTxSkewCompensation(self, Value):
        self.dsp.WriteRegister(0x8F0000F4, Value[0])
        self.dsp.WriteRegister(0x8F000188, Value[1])


    def SetVga(self, VGAVal):
        self.b.mdio_write(0xd44b, VGAVal)
    
    def GetVga(self):
        return self.b.mdio_read(0xd44b)

    def SetRxVOA(self, VOAaval):
        VOADAC = Aout(self.b, 'RX_VOA_DAC')
        VOADAC.aval = VOAaval
        
    
    def GetFecBer(self):        
##        Reg = (Ser.mdio_read(0x9050)<<16) | Ser.mdio_read(0x9051)
##        return struct.unpack('<f', struct.pack('<I',Reg))[0]
        FecBer = self.b.mdio_read_float(0x9050,1)
        while(math.isnan(FecBer)):
            FecBer = self.b.mdio_read_float(0x9050,1)
        
        return FecBer

    def ReadModuleBer(self,Cycles):
        b = self.b
        Ber = [[],[]]        
        for i in range(Cycles):            
            FecBer = self.b.mdio_read_float(0x9050,1)                                                   
            PostBer = self.b.mdio_read_uint64(0x9052,1)
        
            Ber[0].append(FecBer)
            Ber[1].append(PostBer)

            if PostBer != 0:
                break            
            time.sleep(1)

        FecBer = sum(Ber[0])/len(Ber[0])
        PostBer = int(sum(Ber[1])/len(Ber[1]))
        return [FecBer, PostBer]

    def ModuleSNGet(self):
        Ser = self.b
        SNList = ''
        for i in range(16):
            RegVal = Ser.mdio_read(0x8044 + i)
            if RegVal == 0 or RegVal == 32:
                continue
            else:
                SNList = SNList + chr(RegVal)
        return SNList

    def ModuleDriverVendorGet(self):
        Ser = self.b
        cdm = DriverSPI(Ser)

        Ser.pin_set('LPW',0)        
        for i in range(100):
            time.sleep(1)
            DrvModel = cdm.vendor            
            if DrvModel != None:
                break
        Ser.pin_set('LPW',1) 
        return DrvModel
    
    def SetTransceiverMode(self, ModeIndex, ModeName):
        self.b.mdio_write(0x900b, ModeIndex - 1)
        time.sleep(1)
        ModeRegVal = self.b.mdio_read(0x900b)

        if ModeIndex == 1 or ModeIndex == 2 or ModeIndex == 3:
            ltx_osr = 1            
        elif ModeIndex == 5:
            ltx_osr = 2
        else:
            ltx_osr = 0

        if (ModeRegVal>>10) & 3 == ltx_osr:
            print('Change Module mode to',ModeName)
            return 1
        else:
            print('please Check Module Version!!')
            return 0
    
    def GetFreqMaxChan(self,GridTHz):
        Ser = self.b 

        FreqStart = (Ser.mdio_read(0x818A)<<8) + Ser.mdio_read(0x818B) + \
                    ((Ser.mdio_read(0x818C)<<8) + Ser.mdio_read(0x818D))/20000
        FreqEnd = (Ser.mdio_read(0x818E)<<8) + Ser.mdio_read(0x818F) + \
                    ((Ser.mdio_read(0x8190)<<8) + Ser.mdio_read(0x8191))/20000
        MaxChan = int((FreqEnd - FreqStart)/GridTHz) + 1
        return [FreqStart,MaxChan]

    def GetFreqRange(self):
        Ser = self.b         

        FreqStart = (Ser.mdio_read(0x818A)<<8) + Ser.mdio_read(0x818B) + \
                    ((Ser.mdio_read(0x818C)<<8) + Ser.mdio_read(0x818D))/20000
        FreqEnd = (Ser.mdio_read(0x818E)<<8) + Ser.mdio_read(0x818F) + \
                    ((Ser.mdio_read(0x8190)<<8) + Ser.mdio_read(0x8191))/20000
        
        return [FreqStart, FreqEnd]
    
    def SetModuleFreq(self,FreqTHz):    
        Ser = self.b        

        WaveReg = Ser.mdio_read(0xb400)
        GridReg = WaveReg&0xA000
        ChanNow = WaveReg&0x3FF
        GridTHz = 0.1
        if GridReg == (0<<13):
            GridTHz = 0.1
        elif GridReg == (1<<13):
            GridTHz = 0.05
        elif GridReg == (2<<13):
            GridTHz = 0.033
        elif GridReg == (3<<13):
            GridTHz = 0.025
        elif GridReg == (4<<13):
            GridTHz = 0.0125
        elif GridReg == (5<<13):
            GridTHz = 0.00625
        else:
            raise ValueError("error grid")

        [FreqStart,MaxChan] = self.GetFreqMaxChan(GridTHz)
            
        FreqNow = round(FreqStart + (ChanNow - 1) * GridTHz,5)
        if FreqNow == FreqTHz:
            Sta = 1
            print('Freq Set %f Ready!'%(FreqTHz))
        else:        
            ChanSet = round((FreqTHz - FreqStart)/GridTHz,1) + 1            
            if ChanSet%1 == 0:
                ChanSet = int(ChanSet)
            else:
                ChanSet = int(ChanSet)
            WaveReg = GridReg + ChanSet
            Ser.mdio_write(0xb400,WaveReg)

    def ModuleCheckReg(self,RegAddr,TarVal,TimeStep,Timeout):
        Ser = self.b
        
        ReadVal = 0
        Flag = 0
        i = 0
        while(i < Timeout):        
            i = i + 1
            print('Check Cycle:',i)
            ReadVal = Ser.mdio_read(RegAddr)                
            if ReadVal == TarVal:
                Flag = 1 
                print('Check Done')
                break
            else:
                time.sleep(TimeStep)
                
            if i == Timeout:                
                print('Check timeout')
        return Flag

    def CheckABCReady(self,Timeout):
        b = self.b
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

    def CheckAPCReady(self,Timeout):
        b = self.b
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

    def CheckModuleLocked(self):
        b = self.b        
        LockFlag = 0
        
        if self.ModuleCheckReg(0x9007,255,1,5):
            LockFlag = 1
        else:
            i = 0
            while( i < 5):
                print('Reset ABC...')
                HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                                 Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]

                DacInit = [2.0, 2.5, 2.0, 2.5, 2.0, 2.5]
                
                for lane in range(6):
                    HeaterDacList[lane].aval = DacInit[lane] + i * 0.2

                self.abc.service = 0
                self.abc.service = 63
                time.sleep(30)
                LockFlag = self.ModuleCheckReg(0x9007,255,1,30)
                if LockFlag == 1:
                    print('Module is Ready!')
                    break
                else:
                    print('Module is not Ready!')
                    i = i + 1
        
        return LockFlag   


    def TiaOADacSet(self, DacList):
        b = self.b     
        OADacList = [Aout(b,'OA_XI'), Aout(b,'OA_XQ'), Aout(b,'OA_YI'), Aout(b, 'OA_YQ')]
        for lane in range(4):
            OADacList[lane].aval = DacList[lane]

    def HeaterDacSet(self, DacList):
        b = self.b     
        HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                         Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]  
        
        for lane in range(6):
            HeaterDacList[lane].aval = DacList[lane]

    def HeaterDacGet(self):
        b = self.b     
        HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                         Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]  
        DacList = []
        for lane in range(6):
            DacList.append(round(HeaterDacList[lane].aval, 3))
        return DacList
    
    def HeaterDacCheck(self, DacInitList, Child_Vpi, Parent_Vpi, CheckType):
        b = self.b   
        ParentLaneList = [2, 5]
        ChildLaneList = [0, 1, 3, 4]
        CheckLaneList = [1, 2, 0, 4, 5, 3]

        HeaterDacList = [Aout(b,'PH_XI_DAC'),Aout(b,'PH_XQ_DAC'),Aout(b,'PH_XP_DAC'),
                         Aout(b,'PH_YI_DAC'),Aout(b,'PH_YQ_DAC'),Aout(b,'PH_YP_DAC')]  

        for lane in range(6):
            print('check lane:',lane)
            if CheckType == 'Child':
                if lane in ParentLaneList:
                    continue
            else:
                if lane in ChildLaneList:
                    continue

            if lane in ParentLaneList:
                Vpi = Parent_Vpi
            else:
                Vpi = Child_Vpi

            Dac_aval = HeaterDacList[lane].aval
            if 1.4 < Dac_aval < 3.2:
                continue
            else:
                print('Update lane:',lane)
                if Dac_aval > 3.2:
                    HeaterDacList[lane].aval = Dac_aval - Vpi * 2
                else:
                    HeaterDacList[lane].aval = Dac_aval + Vpi * 2
                time.sleep(5)            
                i = 0
                while(i < 60):
                    if self.abc.stage_get(CheckLaneList[lane]) == 1:
                        break
                    else:
                        i = i + 1
                        time.sleep(1)
                    if i == 60:
                        print('HeaterDacCheck %d fail'%(lane))
                        return 0
        return 1
    
    def GetMaxMaxMaxPointFromMinMinQuad(self, MinMinQuad, Child_Vpi):
        MaxMaxMax = []
        for i in range(6):
            if i == 2 or i == 5:
                MaxMaxMax.append(MinMinQuad[i])
            else:
                for j in [-1, 1]:
                    MaxTmp = MinMinQuad[i] + Child_Vpi * j
                    if 1.4 <  MaxTmp < 3.0:
                        break
                MaxMaxMax.append(round(MaxTmp, 3))
        return MaxMaxMax


    def GetGAAvg(self):
        b = self.b
        GAList = [Ain(self.b,'GA_XI'), Ain(self.b,'GA_XQ'), Ain(self.b,'GA_YI'), Ain(self.b,'GA_YQ')]

        GAAdc = 0
        for lane in range(4):
            GAAdc = GAAdc + GAList[lane].aval

        return GAAdc / 4

    def GetSiopDDM(self,Coeff):
        x = self.GetGAAvg()
        y = 0
        Order = len(Coeff)
        for i in range(Order):
            y = y + x **(Order - 1 - i) * Coeff[i]
        return y

    def Tx_MuteApi(self, MuteList):  ##MuteList[XI,XQ,YI,YQ], 0:unmute 1:mute
        b = self.b
        dsp = Canopus(b)
        ca = CanopusApi(dsp)    

        if (b.mdio_read(0x900b)>>10 & 0x3) == 1: #high sr
            MuteDspAmpSet = 1
            unMuteDspAmpSet = 0
            DspApi = ca.SetLineEgressLaneMute
        else: #low sr
            MuteDspAmpSet = 0xffff
            unMuteDspAmpSet = 0
            DspApi = ca.SetLineEgressLowSrLaneAttenuation
            
        for lane in range(4):
            if MuteList[3 - lane] == 0: # [XI,XQ,YI,YQ] -> [VQ,VI,HQ,HI]
                DspApi(lane,unMuteDspAmpSet)
            else:
                DspApi(lane,MuteDspAmpSet)            
    
    def GetMSEAvg(self, cycle):
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)

        MSETmp = 0
        for i in range(cycle):
            MSE = []
            DspStatus = dsp.get_line_ingress_status()
            MSE.append(DspStatus['mse_hi'])
            MSE.append(DspStatus['mse_hq'])
            MSE.append(DspStatus['mse_vi'])
            MSE.append(DspStatus['mse_vq'])
            MSETmp = MSETmp + sum(MSE)/4
        return (MSETmp/cycle)

    def GetMSEAvg_RegValue(self, cycle):
        MSETmp = 0
        for i in range(cycle):
            MSE = []
            Register = 0x97cc
            for k in range(4):
                MSE.append(10*np.log10(self.b.mdio_read(Register + k)/2**11))
            if cycle > 1 and i < (cycle - 1):
                time.sleep(1)
            MSETmp = MSETmp + sum(MSE)/4
        return (MSETmp/cycle)

    def GetMSE(self):
        dsp = Canopus(self.b)
        ca = CanopusApi(dsp)
        MSE = []
        DspStatus = dsp.get_line_ingress_status()
        MSE.append(DspStatus['mse_hi'])
        MSE.append(DspStatus['mse_hq'])
        MSE.append(DspStatus['mse_vi'])
        MSE.append(DspStatus['mse_vq'])
        
        return MSE

    def SetDrvGain(self, GainList):
        cdm = DriverSPI(self.b)
        for lane in range(4):
            cdm.gain_set(lane, int(GainList[lane]))

    def GetDrvGain(self):        
        cdm = DriverSPI(self.b)
        
        PeakingList = []
        for lane in range(4):                   
            PeakingList.append(cdm.gain_get(lane))
        return PeakingList

    def ModuleOSNRSet(self,Tar,offset):#set OSNR to target by AQ2200.VOA
        SetFlag = 0
        
        OSNRRead = self.CaliCondition.ReadOSNR()
        if abs(Tar - OSNRRead) < offset:
            SetFlag = 1
        else:
            if self.CaliCondition.GetASEVOA() > 40:
                self.CaliCondition.SetASEVOA(20)

            ASEVOAInit = self.CaliCondition.GetASEVOA()
            OSNRInit = self.CaliCondition.ReadOSNR()
            VOAAttTheta = Tar - OSNRInit
            ASEVOASet = ASEVOAInit - VOAAttTheta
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

    def ModulePowerOutputSet(self,Tar,offset): #set txPower to target by 0xb410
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
        '''
        set RxPower to target by M8163B.RXVOA
        '''
        
        RxPowerRead = self.CaliCondition.ReadRxPower()
        if abs(Tar - RxPowerRead) < offset:
            SetFlag = 1
        else:            
            RxVOAInit = self.CaliCondition.GetRxVOA()
            if RxVOAInit > 50 or RxVOAInit <=0:
                RxVOAInit = 20
                self.CaliCondition.SetRxVOA(20)
            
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



            