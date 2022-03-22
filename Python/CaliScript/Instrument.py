

##import visa
import pyvisa as visa
import time

LIGHT_SPEED = 299792.458  # km/s


class M_AQ6370D:
    def __init__(self):
        self.gpib_inst = None    
    
    def Connect(self,osa_addr):
        self.visa_dll = 'c:/windows/system32/visa32.dll'
        self.rm = visa.ResourceManager(self.visa_dll)
        self.gpib_addr = osa_addr
        self.gpib_inst = self.rm.open_resource(self.gpib_addr)

    def osa_scan_mode(self,mode):
##        mode：REPeat/SINGle/AUTO   2/1/3
        write_value = ':INITIATE:SMODE %s' %(mode)
        self.gpib_inst.write(write_value)
        write_value = ':INITIATE'
        self.gpib_inst.write(write_value)
        time.sleep(1)
    def osa_sweep(self):
        #sweep
        write_value = ':INITIATE'
        self.gpib_inst.write(write_value)
        time.sleep(1)
    def osa_scan_stop(self):
        write_value = ':ABORt'
        self.gpib_inst.write(write_value)
    def osa_marker_clear(self):
        write_value = ':CALCulate:MARKer:AOFF'
        self.gpib_inst.write(write_value)
    def osa_peak_search(self):
        write_value = ':CALCulate:MARKer:MAXimum'
        self.gpib_inst.write(write_value)
    def osa_next_level_search(self):
        write_value = ':CALCulate:MARKer:MAXimum:NEXT'
        self.gpib_inst.write(write_value)

    def osa_center_wavelengh(self,freq,unit):
        write_value = ':SENSE:WAVELENGTH:CENTER %s'%(str(freq)+unit)
        self.gpib_inst.write(write_value)
        time.sleep(2)
        
    def osa_sweep_speed(self,speed = 2):
        write_value = ':SENSE:SWEEP:SPEED %s' %(speed)
        # value= 1x|2x|0|1
        self.gpib_inst.write(write_value)
    def osa_span_wavelengh(self,lengh,unit):
        
        write_value = ':SENSE:WAVELENGTH:SPAN %s' %(str(lengh)+unit)  #unit=M|HZ
        self.gpib_inst.write(write_value)

    def osa_resolution(self,unit=4000000000):
        write_value = ':SENSE:BANDWIDTH:RESOLUTION %sHz' % (unit)
        self.gpib_inst.write(write_value)

    def osa_bandwidth(self,width,unit):
        write_value = ':SENSE:BANDWIDTH:RESOLUTION %s' %(str(width)+unit)
        self.gpib_inst.write(write_value)

    def osa_SMSR_Mode(self,value):
        write_value = ':CALCULATE:PARAMETER:SMSR:MODE SMSR%s' % value
        self.gpib_inst.write(write_value)

    def osa_auto_calculate(self):
        self.gpib_inst.write(':CALCulate:AUTO ON')

    def osa_AutoOffset(self,value):
        write_value = ':CALIBRATION:ZERO %s' % (value)
        #value= ON/OFF/ONCE
        self.gpib_inst.write(write_value)

    def osa_analysis(self,operation):
        # self.osa_sweep()
        write_value = ':CALCULATE:CATEGORY %s' %(operation)
        #operation: SWTHresh|SWENvelope|SWRMs|SWPKrms|NOTCh|DFBLd|FPLD|LED|SMSR|POWer|PMD|OSNR|WDM|NF|FILPk|FILBtm|WFPeak|WFBTm|COLor
        self.gpib_inst.write(write_value)
        self.gpib_inst.write(":CALCulate")
        data = self.gpib_inst.query(':CALCulate:DATA?')
        return data

    def OSNR(self):    
        data=self.osa_analysis('WDM')
        data=data.split(',')
        return float(data[6])
    
    def osa_span_range(self,start,stop,uinit):
        write_value = ':SENS:WAV:STAR %f%s;:SENS:WAV:STOP %f%s' % (start,uinit, stop,uinit)
        # write_value = ':SENS:WAV:STAR %fTHZ;:SENS:WAV:STOP %fTHZ' % (start, stop)
        self.gpib_inst.write(write_value)
    
    def set_trace_attribute(self, trace_name, attr):
        if trace_name not in ['TRA', 'TRB', 'TRC', 'TRD', 'TRE', 'TRF', 'TRG']:
            raise ValueError('Invalid trace_name: %r' % trace_name)
        if attr not in ['WRIT', 'FIX', 'MAX', 'MIN', 'RAVG', 'CALC']:
            raise ValueError('Invalid attr: %r' % attr)
        return self.gpib_inst.write(':TRAC:ATTR:%s %s' % (trace_name, attr))
    
    def set_trace_display(self, trace_name, state):
        if trace_name not in ['TRA', 'TRB', 'TRC', 'TRD', 'TRE', 'TRF', 'TRG']:
            raise ValueError('Invalid trace_name: %r' % trace_name)
        if not isinstance(state, bool):
            raise TypeError('Parameter state should be bool')
        state_str = 'ON' if state else 'OFF'
        return self.gpib_inst.write(':TRAC:STAT:%s %s' % (trace_name, state_str))
    
    def set_active_trace(self, trace_name):
        if trace_name not in ['TRA', 'TRB', 'TRC', 'TRD', 'TRE', 'TRF', 'TRG']:
            raise ValueError('Invalid trace_name: %r' % trace_name)
        return self.gpib_inst.write(':TRAC:ACT %s' % trace_name)
    
    def get_trace_data_x(self, trace_name):
        if trace_name not in ['TRA', 'TRB', 'TRC', 'TRD', 'TRE', 'TRF', 'TRG']:
            raise ValueError('Invalid trace_name: %r' % trace_name)
        result_str = self.gpib_inst.query(':TRACE:X? %s' % trace_name)
        result_list = [float(i) for i in result_str.split(',')]
        return result_list

    def get_trace_data_y(self, trace_name):
        if trace_name not in ['TRA', 'TRB', 'TRC', 'TRD', 'TRE', 'TRF', 'TRG']:
            raise ValueError('Invalid trace_name: %r' % trace_name)
        result_str = self.gpib_inst.query(':TRACE:Y? %s' % trace_name)
        result_list = [float(i) for i in result_str.split(',')]
        return result_list

    def Close(self):
        self.gpib_inst.close()

class AQ2200:
    def __init__(self):
        self.gpib_inst = None
        self.max_att = 40

    def Connect(self,addr):        
        self.visa_dll = 'c:/windows/system32/visa32.dll'        
        self.rm = visa.ResourceManager(self.visa_dll)
        self.gpib_inst = self.rm.open_resource(addr)

    def SetAttFreq(self,THz,slot):
        value = round(LIGHT_SPEED/THz, 4)
        self.gpib_inst.write(":INP%d:WAV " % (slot) + str(value) + "NM")
        time.sleep(0.5)

    def SetPowerFreq(self,THz,slot):
        value = round(LIGHT_SPEED/THz, 4)
        self.gpib_inst.write(":sens%d:pow:wav " % (slot) + str(value) + "NM")
        time.sleep(0.5)

    def GetPower(self,slot,chan):
        data = self.gpib_inst.query(":FETC%d:CHAN%d:POW?" % (slot,chan))
        return float(data)

    def VOASwitch(self,slot,Status):
        if Status == 1:
            Status = 1
        else:
            Status = 0
        self.gpib_inst.write(":OUTP" + str(slot) + " " + str(Status))
        time.sleep(0.5)

    def GetVOAAtt(self,slot):
        data = self.gpib_inst.query(":INP%d:ATT?" % (slot))
        return float(data)

    def SetVOAAtt(self,value,slot):
        if value > self.max_att:
            value = self.max_att
        self.gpib_inst.write("INP" + str(slot) + ":ATT " + str(value) + "dB")
        time.sleep(0.5)

    def SetOpmFreq(self,THz):
        self.SetPowerFreq(THz,1)

    def SetASEVOAFreq(self,THz):
        self.SetAttFreq(THz,3)

    def ASEVOA_Switch(self,Sta):
        self.VOASwitch(3,Sta)

    def ASEVOA_Get(self):
        return self.GetVOAAtt(3)

    def ASEVOA_Set(self,att):
        self.SetVOAAtt(att,3)
         

    def SetTxVOAFreq(self,THz):
        self.SetAttFreq(THz,2)

    def TxVOA_Switch(self,Sta):
        self.VOASwitch(2,Sta)

    def TxVOA_Get(self):
        return self.GetVOAAtt(2)

    def TxVOA_Set(self,att):
        self.SetVOAAtt(att,2)

    def Close(self):
        self.gpib_inst.close()
    

class M8163B:
    def __init__(self):
        self.gpib_inst = None
        self.max_att = 60

    def Connect(self,addr):        
        self.visa_dll = 'c:/windows/system32/visa32.dll'        
        self.rm = visa.ResourceManager(self.visa_dll)
        self.gpib_inst = self.rm.open_resource(addr)

    def GetPower(self,slot,channel):
        data = self.gpib_inst.query(":FETC%d:CHAN%d:POW?" % (slot, channel))
        if not data:
            raise ValueError('Empty return for get_power_value')
        value = float(data)
        return value

    def SetPowerUnit_dBm(self,slot,channel):
        self.gpib_inst.write(":SENS%d:CHAN%d:POW:UNIT %d" % (slot, channel, 0))
        time.sleep(0.5)

    def SetOpmFreq(self,THz,slot,channel):
        Val = round(LIGHT_SPEED/THz, 4)
        self.gpib_inst.write(":sens%d:chan%d:pow:wav %sNM" % (slot, channel, Val))
        time.sleep(0.5)

    def SetVOAFreq(self,THz,slot):
        Val = round(LIGHT_SPEED/THz, 4)
        self.gpib_inst.write(":INP"+str(slot)+":WAV " + str(Val) + "NM")
        time.sleep(0.5)

    def GetAtt(self,slot):
        data = self.gpib_inst.query(":INP" + str(slot) + ":ATT?")
        att = float(data)
        return att

    def SetAtt(self,value,slot):
        if value > self.max_att:
            value = self.max_att
        self.gpib_inst.write("INP" + str(slot) + ":ATT " + str(value) + "dB")
        time.sleep(0.5)
        
    def VOASwitch(self,slot,Status = 1):
        if Status == 1:
            Status = 1
        else:
            Status = 0
        self.gpib_inst.write(":OUTP" + str(slot) + " " + str(Status))
        time.sleep(0.5)

    def RxVoa_Switch(self,Status=1):
        self.VOASwitch(1,Status)
    
    def RxVOA_SetFreq(self,THz):
        self.SetVOAFreq(THz,1)

    def RxVOA_GetAtt(self):
        return self.GetAtt(1)

    def RxVOA_SetAtt(self,val):
        self.SetAtt(val,1)
        
    def TxOpm_SetFreq(self,THz):
        self.SetOpmFreq(THz,2,2)

    def RxOpm_SetFreq(self,THz):
        self.SetOpmFreq(THz,2,1)
        
    def TxOpm_SetUnitdBm(self):
        self.SetPowerUnit_dBm(2,2)

    def RxOpm_SetUnitdBm(self):
        self.SetPowerUnit_dBm(2,1)
        
    def TxOpm_GetPowerdBm(self):
        return self.GetPower(2,2)

    def RxOpm_GetPowerdBm(self):
        return self.GetPower(2,1)

    def Close(self):
        self.gpib_inst.close()

class N7752:
    def __init__(self):
        self.gpib_inst = None

    def Connect(self,addr):        
        self.visa_dll = 'c:/windows/system32/visa32.dll'        
        self.rm = visa.ResourceManager(self.visa_dll)
        self.gpib_inst = self.rm.open_resource(addr)

    def GetPower(self,slot):
        data = self.gpib_inst.query(":FETC%d:POW?" % (slot))
        if not data:
            raise ValueError('Empty return for get_power_value')
        value = float(data)
        return value
    
    def SetOpmFreq(self,THz,slot):
        Val = round(LIGHT_SPEED/THz, 4)
        self.gpib_inst.write(":sens%d:pow:wav %sNM" % (slot, Val))
        time.sleep(0.5)

class OTF:
    def __init__(self):
        self.gpib_inst = None

    def Connect(self,addr):        
        self.visa_dll = 'c:/windows/system32/visa32.dll'        
        self.rm = visa.ResourceManager(self.visa_dll)
        self.gpib_inst = self.rm.open_resource(addr)

    def GetFreq(self):
        data = self.gpib_inst.query(":FREQ?")
        return float(data)

    def SetFreq(self,THz):
        self.gpib_inst.write(":FREQ %sTHZ" % ( THz))
        time.sleep(0.5)

    def GetBW(self):
        Freq = self.GetFreq() / 1e12
        data = self.gpib_inst.query(":BAND?")
        BW_nm = float(data)
        FreqPost = LIGHT_SPEED/(LIGHT_SPEED/Freq + BW_nm / 2 * 1e9)
        FreqPre = LIGHT_SPEED/(LIGHT_SPEED/Freq - BW_nm / 2 * 1e9)
        BW_GHZ = round((FreqPre - FreqPost) * 1000)
        return BW_GHZ

    def SetBW(self,BW_GHZ):
        Freq = self.GetFreq() / 1e12
        FreqPost = Freq + BW_GHZ/2000
        FreqPre = Freq - BW_GHZ/2000
        BW_nm = LIGHT_SPEED/FreqPre - LIGHT_SPEED/FreqPost
        self.gpib_inst.write(":BAND %snm" % (BW_nm))
        time.sleep(0.5)
    
    def WaveOffset(self, Value = None):
        if Value == None:
            data = self.gpib_inst.query(':OFFS?')
            offset = float(data)*10**9
            return offset
        else:
            min_wl_offs = float(self.gpib_inst.query(':OFFS? MIN'))*10**9
            max_wl_offs = float(self.gpib_inst.query(':OFFS? MAX'))*10**9
            if min_wl_offs <= Value <= max_wl_offs:
                self.gpib_inst.write(':OFFS '+str(Value)+'nm')

    def Close(self):
        self.gpib_inst.close()

# OTF = OTF()
##OTF.Connect('GPIB0::1::INSTR')
##OTF.SetFreq(194.3)
##OTF.SetBW(78)
##print(OTF.GetBW())

##N7752 = N7752()
##N7752.Connect('GPIB0::20::INSTR')
##N7752.SetOpmFreq(193.6,5)
##print(N7752.GetPower(5))

# M8163B = M8163B()
##M8163B.Connect('GPIB0::10::INSTR')
##M8163B.TxOpm_SetUnitdBm()
##M8163B.RxOpm_SetUnitdBm()
##M8163B.RxVOA_SetFreq(193.6)
##M8163B.RxVOA_SetAtt(12.3)
##M8163B.RxVoa_Switch(1)
##print(M8163B.GetAtt(1))

    

# AQ2200 = AQ2200()
#AQ2200.Connect('GPIB0::20::INSTR')
##AQ2200.SetOpmFreq(193.6)
##AQ2200.SetASEVOAFreq(193.6)
##AQ2200.SetTxVOAFreq(193.6)
##AQ2200.ASEVOA_Switch(1)
##AQ2200.TxVOA_Switch(1)
##AQ2200.ASEVOA_Set(13.232)
##AQ2200.TxVOA_Set(13.232)
##print(AQ2200.ASEVOA_Get())
##print(AQ2200.TxVOA_Get())


# osa = M_AQ6370D()
##osa.Connect('GPIB0::1::INSTR')
##osa.osa_resolution(200e9)
##osa.osa_center_wavelengh(193.6,'THZ')
##osa.osa_span_wavelengh(1e12,'HZ')
##osa.osa_scan_mode(1)
##osa.osa_AutoOffset('OFF')
##osa.osa_sweep_speed('2x')
##print(osa.OSNR())
