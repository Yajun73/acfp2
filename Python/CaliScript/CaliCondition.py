import sys
sys.path.append('..')

from Instrument import M_AQ6370D
from Instrument import AQ2200
from Instrument import M8163B
from Instrument import OTF
import time
import csv

OTF = OTF()
M8163B = M8163B()
AQ2200 = AQ2200()
osa = M_AQ6370D()

LIGHT_SPEED = 299792.458  # km/s
OSA_ADDR = 'GPIB0::1::INSTR'
OPM_ADDR = 'GPIB0::10::INSTR'
VOA_ADDR = 'GPIB0::20::INSTR'
OTF_ADDR = 'GPIB0::27::INSTR'

class CALICONDITION:
    def OSAInit(self,Freq,DspModeIndex):
        if DspModeIndex == 2:   #C_200G_16QAM_PS
            OSARes = 0.5
        else:
            OSARes = 1
            
        osa.Connect(OSA_ADDR)
        osa.osa_bandwidth(OSARes,'NM')
        value = round(LIGHT_SPEED/Freq, 4)
        osa.osa_center_wavelengh(value,'NM')
        osa.osa_span_wavelengh(8,'NM')
        osa.osa_scan_mode(2)
        osa.osa_AutoOffset('OFF')
        osa.osa_sweep_speed('2x')
        print('OSA init Success!')
        osa.Close()
        
    def OpmInit(self,Freq):
        M8163B.Connect(OPM_ADDR)
        M8163B.TxOpm_SetUnitdBm()
        M8163B.RxOpm_SetUnitdBm()
        M8163B.RxVOA_SetFreq(Freq)
        print('M8163B init Success!')
        M8163B.Close()

    def VOAInit(self,Freq):
        AQ2200.Connect(VOA_ADDR)
        AQ2200.SetOpmFreq(Freq)        
        AQ2200.SetASEVOAFreq(Freq)
        AQ2200.SetTxVOAFreq(Freq)
        print('AQ2200 init Success!')
        AQ2200.Close()

    def OTFInit(self,Freq,DspModeIndex):
        if DspModeIndex == 2:  # C_200G_16QAM_PS
            BW = 50
        else:
            BW = 75            
        OTF.Connect(OTF_ADDR)
        OTF.SetFreq(Freq)
        time.sleep(1)
        OTF.SetBW(BW)
        print('OTF init Success!')
        OTF.Close()

    def OTFSetFreq(self, Freq):
        OTF.Connect(OTF_ADDR)
        OTF.SetFreq(Freq)
        time.sleep(1)
        OTF.Close()

    def OTFGet(self):
        OTF.Connect(OTF_ADDR)
        print(OTF.GetBW())
        print(OTF.GetFreq())
        print(OTF.WaveOffset())
        OTF.Close()       


    def InstrumentInit(self,Freq,DspModeIndex):
        self.OSAInit(Freq,DspModeIndex)
        self.OpmInit(Freq)
        self.VOAInit(Freq)
        self.OTFInit(Freq,DspModeIndex)
        # self.SetTxVOA(25)
        self.SetASEVOASwitch(1)
        self.SetRxVOASwitch(1)

    def InstrumentClose(self):
        OTF.Close()
        AQ2200.Close()
        M8163B.Close()
        osa.Close()

    def ReadOSNR(self):
        osa.Connect(OSA_ADDR)
        OSNRRead = osa.OSNR()
        osa.Close()
        return OSNRRead

    def ReadRefPower(self):
        AQ2200.Connect(VOA_ADDR)
        Power = AQ2200.GetPower(1,1)
        AQ2200.Close()
        return Power
    
    def ReadTxPower(self):
        M8163B.Connect(OPM_ADDR)
        Power = M8163B.TxOpm_GetPowerdBm()
        M8163B.Close()
        return Power

    def ReadRxPower(self):
        M8163B.Connect(OPM_ADDR)
        Power = M8163B.RxOpm_GetPowerdBm()
        M8163B.Close()
        return Power    

    def SetRxVOA(self,Att):
        M8163B.Connect(OPM_ADDR)
        M8163B.RxVOA_SetAtt(Att)
        M8163B.Close()
        time.sleep(1)

    def GetRxVOA(self):
        M8163B.Connect(OPM_ADDR)
        Att = M8163B.RxVOA_GetAtt()
        M8163B.Close()
        return Att

    def SetTxVOA(self,Att):
        AQ2200.Connect(VOA_ADDR)
        AQ2200.TxVOA_Set(Att)
        AQ2200.Close()
        time.sleep(1)
        
    def SetASEVOA(self,Att):
        AQ2200.Connect(VOA_ADDR)            
        AQ2200.ASEVOA_Set(Att)
        AQ2200.Close()
        time.sleep(1)

    def SetASEVOASwitch(self,Sta):
        AQ2200.Connect(VOA_ADDR)            
        AQ2200.ASEVOA_Switch(Sta)
        AQ2200.Close()

    def SetRxVOASwitch(self,Sta):
        M8163B.Connect(OPM_ADDR)            
        M8163B.RxVoa_Switch(Sta)
        M8163B.Close()

    def GetASEVOA(self):
        AQ2200.Connect(VOA_ADDR)
        Att = AQ2200.ASEVOA_Get()
        AQ2200.Close()
        return Att

    def OSAOutbandOSNRNoise(self,Freq,Step):
        osa.Connect(OSA_ADDR)
        TestWavelength = round(LIGHT_SPEED/Freq, 4)    
        osa.set_trace_attribute('TRB','WRIT')
        osa.set_trace_display('TRB',True)
        # osa.osa_bandwidth(0.1,'NM')
        osa.osa_span_range(round(LIGHT_SPEED/196.675, 4),round(LIGHT_SPEED/190.675, 4),'NM')       
        osa.osa_sweep()
        # time.sleep(3)
        osa.set_trace_attribute('TRB','FIX')
        osa.set_active_trace('TRB')
        Data_X = osa.get_trace_data_x('TRB')
        Data_Y = osa.get_trace_data_y('TRB')
        
        DataFile = open('test-01.csv','a')
        DataFile.write("{},{},{}\n".format('Wavelength', 'Freq', 'Power'))
        for i in range(len(Data_X)):
            DataFile.write("{},{},{}\n".format(Data_X[i], LIGHT_SPEED/Data_X[i], Data_Y[i]))
            DataFile.flush()
        DataFile.close()
        # OutbandNoise = -100
        # for i in range(len(Data_X)):
        #     wl = Data_X[i]*10**9
        #     if not(TestWavelength - Step < wl < TestWavelength + Step):
        #         if OutbandNoise < Data_Y[i]:
        #             OutbandNoise = Data_Y[i]
        #             WaveGet = wl
        #         # OutbandNoise = max([OutbandNoise,Data_Y[i]])
        # OutbandNoise = osa.PowerAnalysis(WaveGet,0.1)
        # osa.set_trace_display('TRB',False)
        # osa.set_active_trace('TRA')
        # osa.clear_all_traces()
        
        # osa.osa_span_wavelengh(8,'NM')
        # osa.osa_scan_mode(1)
        # # osa.osa_bandwidth(1,'NM')
        
        return OutbandNoise
    
    
    

    

    
        
        
    

             
        

    
