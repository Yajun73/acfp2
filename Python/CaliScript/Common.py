import sys
sys.path.append('..')

import time

from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.abc import ABC
from chameleon.cdm import DriverSPI
from chameleon.apc import APC

class COMMON:
    def __init__(self, broker):
        self.b = broker
        self.dsp = Canopus(self.b)
        self.ca = CanopusApi(self.dsp)
        self.abc = ABC(self.b)
    
    def Password(self):
        self.b.mdio_write(0xb000,0x8765)
        self.b.mdio_write(0xb001,0x4321)

    def Disable_RxVOALoop(self):
        self.Password()
        self.b.mdio_write(0x9063,0)
    
    def GetFecBer(self):
##        Reg = (Ser.mdio_read(0x9050)<<16) | Ser.mdio_read(0x9051)
##        return struct.unpack('<f', struct.pack('<I',Reg))[0]
        return self.dsp.ber()['pre-fec-ber']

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
            if DrvModel != 0:
                break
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
    
    def SetModuleFreq(self,FreqTHz):    
        Ser = self.b        

        WaveReg = Ser.mdio_read(0xb400)
        GridReg = WaveReg&0xA000
        ChanNow = WaveReg&0x3FF
        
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
                time.sleep(0.5)
                LockFlag = self.ModuleCheckReg(0x9007,255,1,60)
                if LockFlag == 1:
                    print('Module is Ready!')
                    break
                else:
                    print('Module is not Ready!')
                    i = i + 1
        
        return LockFlag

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



            