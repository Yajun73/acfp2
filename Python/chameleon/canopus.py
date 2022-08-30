from .broker import Broker
from .ain import Ain
from .dpin import DPin
import time
import struct
import math
from .config import Config
# from .common import dumpHex

class Canopus:
#old format
    DSP_MODE_200G_QPSK = 0
    DSP_MODE_400ZR = 1
    DSP_MODE_16QAM_PS = 2
    DSP_MODE_100G_QPSK = 3
    DSP_MODE_400G_16QAM = 4
    DSP_MODE_200G_16QAM = 5
    DSP_MODE_400G_16QAM_PS = 6
#new format
    CANOPUS_MODE_200G_QPSK = 0
    CANOPUS_MODE_200G_16QAM_PS = 1
    CANOPUS_MODE_400G_16QAM_SDFEC = 2
    CANOPUS_MODE_400G_16QAMps_67Gbd = 3
    CANOPUS_MODE_400G_16QAMps_69Gbd = 4
    CANOPUS_MODE_400G_16QAM_ZR = 5
    CANOPUS_MODE_400G_16QAM_ZR_Plus = 6

    DENEB_MODE_400G_16QAM_ZR = 16
    DENEB_MODE_100G_QPSK_OpenZR_Plus = 17
    DENEB_MODE_200G_QPSK_OpenZR_Plus = 18
    DENEB_MODE_300G_8QAM_OpenZR_Plus = 19
    DENEB_MODE_400G_16QAM_OpenZR_Plus = 20
    DENEB_MODE_100G_QPSK_OpenRoadm = 21
    DENEB_MODE_200G_16QAM_OpenRoadm = 22
    DENEB_MODE_200G_QPSK_OpenRoadm = 23
    DENEB_MODE_300G_8QAM_OpenRoadm = 24
    DENEB_MODE_400G_16QAM_OpenRoadm = 25
        
    IPHI_HOST_MODULATION_HM_NRZ = 1
    
    def __init__(self, broker):
        self._b = broker
        self._vdd18_en = DPin(broker, 'EN_DSP_VDD18')
        self._vdd18 = Ain(broker, 'DSP_VDD18_ADC')
        self._vdd_en = DPin(broker, 'EN_DSP_VDD')
        self._vdd = Ain(broker, 'DSP_VDD_ADC')
        self._vddm_en = DPin(broker, 'EN_DSP_VDDM')
        self._vddm = Ain(broker, 'DSP_VDDM_ADC')
        self._vdda_en = DPin(broker, 'EN_DSP_VDDA')
        self._vdda = Ain(broker, 'DSP_VDDA_ADC')
        self._vdda12_en = DPin(broker, 'EN_DSP_VDDA12')
        self._vdda12 = Ain(broker, 'DSP_VDDA12_ADC')
        self._rstn = DPin(broker, 'DSP_RST_N')
        self._config = Config(broker)        

    def reset(self):
        self._rstn.state = 0
        time.sleep(0.001)
        self._rstn.state = 1

    def bringup_host_spi(self):
        self.trw(0x00800C1C, 0xFFFFFFFF)
        self.trw(0x00800C20, 0x0003FFFF)
        self.trw(0x00800004, 0x00000000)
        self.trw(0x00800004, 0x30000000)

    def startup(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass

    def api(self, byteArray):
        while not self._b.ddb_idle():
            pass
        txlen = len(byteArray)
        #dumpHex('send:', byteArray)
        i = 0
        while i < (txlen/2):
            self._b.mdio_write(0x9c03+i, (byteArray[2*i]) | (byteArray[2*i+1] << 8))
            i += 1
        if txlen%2:
            self._b.mdio_write(0x9c03+i, byteArray[2*i])
            i += 1
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, i+1) #payload size
        self._b.mdio_write(0x9c00, 0x0f07)

        while self._b.ddb_cip():
            pass

        resArray = []
        rxlen = self._b.mdio_read(0x9c01)
        i = 0
        while i < rxlen:
            data = self._b.mdio_read(0x9c02+i)
            resArray.append(data>>8)
            resArray.append(data & 0xFF)
            i += 1
        #dumpHex('resp:', resArray)
        return struct.pack('%sB'%len(resArray), *resArray)

    def send_command(self, data):#use this command for inphi canopus_api.py
        # print(data)
        length = len(data)
        i = 0
        while i < length:
            data[i] = data[i] & 0xff
            i += 1
        rsp = self.api(bytearray(data)) 
        # print(rsp)
        return rsp

    def state(self):
        return self._b.mdio_read(0xd80a)

    def isReady(self):
        return self.state() == 9
    
    def poll(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def power(self, on):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0E)
        self._b.mdio_write(0x9c03, on)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass

    def trw(self, addr, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, val & 0xffff)
        self._b.mdio_write(0x9c06, val >> 16)
        self._b.mdio_write(0x9c01, 5)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass

    def rr(self, addr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0A)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass
        h1 = self._b.mdio_read(0x9c02)
        h2 = self._b.mdio_read(0x9c03)
        return h1 << 16 | h2

    def rw(self, addr, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0B)
        self._b.mdio_write(0x9c03, addr & 0xffff)
        self._b.mdio_write(0x9c04, addr >> 16)
        self._b.mdio_write(0x9c05, val & 0xffff)
        self._b.mdio_write(0x9c06, val >> 16)
        self._b.mdio_write(0x9c01, 5)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass

    def load_firmware(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0f)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f07)
        while self._b.ddb_cip():
            pass

    def ReadRegister(self, regaddr):
        request = b'\x0c\x00\xe4\x01\x08\x00\x00\x00' + struct.pack('<I', regaddr)
        return self.api(request)

    def read_register(self, regaddr):
        response = self.ReadRegister(regaddr)
        return struct.unpack('<I', response[0x04:0x08])[0]

    def WriteRegister(self, regaddr, regval):
        request = b'\x10\x00\xe3\x01\x08\x00\x00\x00' + \
                  struct.pack('<I', regaddr) + \
                  struct.pack('<I', regval)
        return self.api(request)

    def SetOtuClientTestPatternGeneratorConfig(self, channel,
                                                     direction,
                                                     signal_type,
                                                     keep_incoming_fs,
                                                     enable):
        request = b'\x10\x00\x76\x01\x04\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', keep_incoming_fs) + \
                  struct.pack('B', enable) + b'\x00\x00\x00'
        return self.api(request)

    def GetOtuClientTestPatternGeneratorConfig(self, channel,
                                                     direction):
        request = b'\x0C\x00\x77\x01\x08\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def SetOtnMaintenanceSignalConfig(self, channel, maintenance_signal):
        request = b'\x0c\x00\x36\x02\x04\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', maintenance_signal) + b'\x00\x00'
        return self.api(request)

    def GetOtnMaintenanceSignalConfig(self, channel):
        request = b'\x0C\x00\x37\x02\x08\x00\x00\x00' + \
                  struct.pack('B', channel) + b'\x00\x00\x00'
        return self.api(request)

    def SetOtuClientTestPatternCheckerConfig(self, channel,
                                                   direction,
                                                   signal_type,
                                                   enable):
        request = b'\x0c\x00\x78\x01\x04\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', enable)
        return self.api(request)

    def GetOtuClientTestPatternCheckerConfig(self, channel,
                                                     direction):
        request = b'\x0C\x00\x79\x01\x08\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def GetOtuTestPatternCheckerStatistics(self, channel, direction):
        request = b'\x0c\x00\x7e\x01\x44\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def get_OtuTestPatternCheckerStatistics(self, channel, direction):
        response = self.GetOtuTestPatternCheckerStatistics(channel, direction)
        rsp = {}
        rsp['accum_prbs_bit_count'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['accum_prbs_error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['max_prbs_bit_count'] = struct.unpack('<Q', response[0x14:0x1c])[0]
        rsp['max_prbs_error_count'] = struct.unpack('<Q', response[0x1c:0x24])[0]
        rsp['min_prbs_bit_count'] = struct.unpack('<Q', response[0x24:0x2c])[0]
        rsp['min_prbs_error_count'] = struct.unpack('<Q', response[0x2c:0x34])[0]
        rsp['instant_prbs_bit_count'] = struct.unpack('<Q', response[0x34:0x3c])[0]
        rsp['instant_prbs_error_count'] = struct.unpack('<Q', response[0x3c:0x44])[0]
        return rsp
    
    def SetPcsTestPatternGeneratorConfig(self, channel,
                                               direction,
                                               signal_type,
                                               enable):
        request = b'\x0c\x00\x7f\x01\x04\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', enable)
        return self.api(request)
    
    def GetPcsTestPatternGeneratorConfig(self, channel, direction):
        request = b'\x0c\x00\x80\x01\x08\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def get_PcsTestPatternGeneratorConfig(self, channel, direction):
        response = self.GetPcsTestPatternGeneratorConfig(channel, direction)
        rsp = {}
        rsp['pcs_signal_type'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['enable'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp    
    
    def SetPcsTestPatternCheckerConfig(self, channel,
                                             direction,
                                             signal_type,
                                             enable):
        request = b'\x0c\x00\x81\x01\x04\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', enable)
        return self.api(request)
    
    def GetPcsTestPatternCheckerConfig(self, channel, direction):
        request = b'\x0c\x00\x82\x01\x08\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def get_PcsTestPatternCheckerConfig(self, channel, direction):
        response = self.GetPcsTestPatternCheckerConfig(channel, direction)
        rsp = {}
        rsp['pcs_signal_type'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['enable'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp    
    
    def GetPcsTestPatternCheckerStatistics(self, channel, direction):
        request = b'\x0c\x00\x83\x01\x44\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)
    
    def get_PcsTestPatternCheckerStatistics(self, channel, direction):
        response = self.GetPcsTestPatternCheckerStatistics(channel, direction)
        rsp = {}
        rsp['accum_bit_count'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['accum_error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['max_bit_count'] = struct.unpack('<Q', response[0x14:0x1c])[0]
        rsp['max_error_count'] = struct.unpack('<Q', response[0x1c:0x24])[0]
        rsp['min_bit_count'] = struct.unpack('<Q', response[0x24:0x2c])[0]
        rsp['min_error_count'] = struct.unpack('<Q', response[0x2c:0x34])[0]
        rsp['instant_bit_count'] = struct.unpack('<Q', response[0x34:0x3c])[0]
        rsp['instant_error_count'] = struct.unpack('<Q', response[0x3c:0x44])[0]
        return rsp
    
    def GetCoreCfecTestPatternCheckerCounters(self):
        request = b'\x08\x00\x12\x02\x18\x00\x00\x00'
        return self.api(request)
    
    def get_CoreCfecTestPatternCheckerCounters(self):
        response = self.GetCoreCfecTestPatternCheckerCounters()
        rsp = {}
        rsp['bit_count'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['resync_count'] = struct.unpack('<I', response[0x14:0x18])[0]
        return rsp
    
    def SetCoreCfecTestPatternGeneratorConfig(self, signal_type, enable):
        request = b'\x0c\x00\x89\x01\x04\x00\x00\x00' + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', enable) + b'\x00\x00'
        return self.api(request)
    
    def GetCoreCfecTestPatternGeneratorConfig(self):
        request = b'\x08\x00\x8a\x01\x08\x00\x00\x00'
        return self.api(request)

    def get_CoreCfecTestPatternGeneratorConfig(self):
        response = self.GetCoreCfecTestPatternGeneratorConfig()
        rsp = {}
        rsp['signal_type'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['enable'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp    
    
    def SetCoreCfecTestPatternCheckerConfig(self, signal_type, enable):
        request = b'\x0c\x00\x8b\x01\x04\x00\x00\x00' + \
                  struct.pack('B', signal_type) + \
                  struct.pack('B', enable) + b'\x00\x00'
        return self.api(request)

    def GetCoreCfecTestPatternCheckerConfig(self):
        request = b'\x08\x00\x8c\x01\x08\x00\x00\x00'
        return self.api(request)

    def get_CoreCfecTestPatternCheckerConfig(self):
        response = self.GetCoreCfecTestPatternCheckerConfig()
        rsp = {}
        rsp['signal_type'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['enable'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp    

    def GetErrorCorrectionStatistics(self, channel, direction):
        request = b'\x0c\x00\x67\x01\x84\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + b'\x00\x00'
        return self.api(request)

    def get_error_correction_statistics(self, channel, direction):
        response = self.GetErrorCorrectionStatistics(channel, direction)
        rsp = {}
        rsp['accum_bit_count'] = struct.unpack('<Q', response[4:0xc])[0]
        rsp['accum_corrected_error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['accum_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x14:0x1c])[0]
        rsp['accum_codeword_count'] = struct.unpack('<Q', response[0x1c:0x24])[0]
        rsp['max_corrected_bit_count'] = struct.unpack('<Q', response[0x24:0x2c])[0]
        rsp['max_corrected_error_count'] = struct.unpack('<Q', response[0x2c:0x34])[0]
        rsp['max_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x34:0x3c])[0]
        rsp['max_codeword_count'] = struct.unpack('<Q', response[0x3c:0x44])[0]
        rsp['min_corrected_bit_count'] = struct.unpack('<Q', response[0x44:0x4c])[0]
        rsp['min_corrected_error_count'] = struct.unpack('<Q', response[0x4c:0x54])[0]
        rsp['min_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x54:0x5c])[0]
        rsp['min_codeword_count'] = struct.unpack('<Q', response[0x5c:0x64])[0]
        rsp['instant_corrected_bit_count'] = struct.unpack('<Q', response[0x64:0x6c])[0]
        rsp['instant_corrected_error_count'] = struct.unpack('<Q', response[0x6c:0x74])[0]
        rsp['instant_uncorrected_codeword_count'] = struct.unpack('<Q', response[0x74:0x7c])[0]
        rsp['instant_codeword_count'] = struct.unpack('<Q', response[0x7c:0x84])[0]
        return rsp

    def SetLoopbackMode(self, loopback_mode, channel, enable):
        request = b'\x0c\x00\x05\x01\x04\x00\x00\x00' + \
                  struct.pack('B', loopback_mode) + \
                  struct.pack('B', channel) + \
                  struct.pack('B', enable) + b'\x00'
        return self.api(request)

    def GetLoopbackMode(self, loopback_mode, channel):
        request = b'\x0c\x00\x06\x01\x08\x00\x00\x00' + \
                  struct.pack('B', loopback_mode) + \
                  struct.pack('B', channel) + b'\x00\x00'
        return self.api(request)

    def get_channels(self):
        return [self._b.mdio_read(0x9006) >> 8, self._b.mdio_read(0x9006) & 0xf]
        
    def get_ch1_id(self):
        # return self._config.dsp_use_channel_1
        return self._b.mdio_read(0x9006) >> 8
    
    def get_ch2_id(self):
        # return self._config.dsp_use_channel_2        
        return self._b.mdio_read(0x9006) & 0xf

    def set_line_loopback(self, enable):
        ch1_id = self.get_ch1_id()
        ch2_id = self.get_ch2_id()   
        print(ch1_id, ch2_id)     
        self.SetLoopbackMode(4, ch1_id, enable)
        self.SetLoopbackMode(4, ch2_id, enable)        

    def GetFawErrorStatistics(self):
        request = b'\x08\x00\x65\x01\x44\x00\x00\x00'
        return self.api(request)
    
    def get_FawErrorStatistics(self):
        response = self.GetFawErrorStatistics()
        rsp = {}
        rsp['accum_fas_bit_count'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['accum_fas_error_count'] = struct.unpack('<Q', response[0xc:0x14])[0]
        rsp['max_fas_bit_count'] = struct.unpack('<Q', response[0x14:0x1c])[0]
        rsp['max_fas_error_count'] = struct.unpack('<Q', response[0x1c:0x24])[0]
        rsp['min_fas_bit_count'] = struct.unpack('<Q', response[0x24:0x2c])[0]
        rsp['min_fas_error_count'] = struct.unpack('<Q', response[0x2c:0x34])[0]
        rsp['instant_fas_bit_count'] = struct.unpack('<Q', response[0x34:0x3c])[0]
        rsp['instant_fas_error_count'] = struct.unpack('<Q', response[0x3c:0x44])[0]
        return rsp

    def SetHostBallMap(self, hrx_mapping, htx_mapping):
        request = b'\x10\x00\x03\x01\x04\x00\x00\x00' + \
                  struct.pack('<I', hrx_mapping) + \
                  struct.pack('<I', htx_mapping)
        return self.api(request)

    def GetHostBallMap(self):
        request = b'\x08\x00\x04\x01\x0c\x00\x00\x00'
        return self.api(request)

    def get_host_ball_map(self):
        response = self.GetHostBallMap()
        rsp = {}
        rsp['hrx_mapping'] = struct.unpack('4B', response[0x4:0x8])
        rsp['htx_mapping'] = struct.unpack('4B', response[0x8:0x0c])
        return rsp

    def SetTransceiverMode(self,
                           path, 
                           line_fec, 
                           pilot_symbol_separation, 
                           line_shaping,
                           line_modulation,
                           bcd_mode,
                           ltx_osr,
                           lrx_osr,
                           reference_clock,
                           signal_type,
                           line_mapping,
                           host_modulation):
        request = b'\x20\x00\x00\x01\x04\x00\x00\x00' + \
                  struct.pack('B', path) + \
                  struct.pack('B', line_fec) + \
                  struct.pack('B', pilot_symbol_separation) + \
                  struct.pack('B', line_shaping) + \
                  struct.pack('B', line_modulation) + \
                  struct.pack('<I', bcd_mode) + \
                  struct.pack('B', ltx_osr) + \
                  struct.pack('B', lrx_osr) + \
                  struct.pack('<I', reference_clock) + \
                  struct.pack('<I', signal_type) + \
                  struct.pack('<I', line_mapping) + \
                  struct.pack('B', host_modulation)
        return self.api(request)

    def FwInternal(self, internal_code, half_rate, control, *skew):
        request = b'\x18\x00\xF3\x00\x04\x00\x00\x00' + \
                  struct.pack('B', internal_code) + \
                  struct.pack('B', half_rate) + \
                  struct.pack('<I', control) + \
                  struct.pack('%sh'%len(skew), *skew) + \
                  b'\x00\x00'         
        return self.api(request)
    
    def GetTransceiverMode(self):
        request = b'\x08\x00\x01\x01\x18\x00\x00\x00'
        return self.api(request)

    def get_transceiver_mode(self):
        response = self.GetTransceiverMode()
        rsp = {}
        rsp['line_fec'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['pilot_symbol_separation'] = struct.unpack('B', response[0x5:0x6])[0]
        rsp['line_shaping'] = struct.unpack('B', response[0x6:0x7])[0]
        rsp['line_modulation'] = struct.unpack('B', response[0x7:0x8])[0]
        rsp['bcd_mode'] = struct.unpack('<I', response[0x8:0xc])[0]
        rsp['ltx_osr'] = struct.unpack('B', response[0xc:0xd])[0]
        rsp['lrx_osr'] = struct.unpack('B', response[0xd:0xe])[0]
        rsp['signal_type_0'] = struct.unpack('B', response[0xe:0xf])[0]
        rsp['signal_type_1'] = struct.unpack('B', response[0xf:0x10])[0]
        rsp['signal_type_2'] = struct.unpack('B', response[0x10:0x11])[0]
        rsp['signal_type_3'] = struct.unpack('B', response[0x11:0x12])[0]
        rsp['line_mapping_0'] = struct.unpack('B', response[0x12:0x13])[0]
        rsp['line_mapping_1'] = struct.unpack('B', response[0x13:0x14])[0]
        rsp['line_mapping_2'] = struct.unpack('B', response[0x14:0x15])[0]
        rsp['line_mapping_3'] = struct.unpack('B', response[0x15:0x16])[0]
        rsp['host_modulation'] = struct.unpack('B', response[0x16:0x17])[0]
        return rsp

    def SetLineEgressHighSrPulseShaping(self, lane,
                                              roll_off_factor,
                                              pulse_shaping_filter):
        request = b'\x0c\x00\x22\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('B', roll_off_factor) + \
                  struct.pack('B', pulse_shaping_filter) + b'\x00'
        return self.api(request)

    def GetLineEgressHighSrPulseShaping(self, lane):
        request = b'\x0c\x00\x23\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_line_egress_high_sr_pulse_shaping(self, lane):
        response = self.GetLineEgressHighSrPulseShaping(lane)
        rsp = {}
        rsp['roll_off_factor'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['pulse_shaping_filter'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp

    def SetLineEgressHighSrLaneAmplitude(self, lane, amplitude):
        request = b'\x0c\x00\x26\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<H', amplitude) + b'\x00'
        return self.api(request)

    def GetLineEgressHighSrLaneAmplitude(self, lane):
        request = b'\x0c\x00\x27\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_LineEgressHighSrLaneAmplitude(self, lane):
        response = self.GetLineEgressHighSrLaneAmplitude(lane)
        return struct.unpack('<H', response[0x4:0x6])[0]

    def get_line_egress_high_sr_lane_amplitude(self, lane):
        response = self.GetLineEgressHighSrLaneAmplitude(lane)
        return struct.unpack('<H', response[0x4:0x6])[0] / (2**17)

    def SetLineEgressHighSrLaneSkew(self, lane, skew):
        request = b'\x0c\x00\x1e\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<h', skew) + b'\x00'
        return self.api(request)

    def GetLineEgressHighSrLaneSkew(self, lane):
        request = b'\x0c\x00\x1f\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def GetLineOpticalChannelMonitorsItem(self, item):
        request = b'\x0c\x00\x40\x01\x0c\x00\x00\x00' + \
                  struct.pack('B', item) + b'\x00\x00\x00'
        return self.api(request)

    def get_GetLineOpticalChannelMonitorsItem(self, item):
        response = self.GetLineOpticalChannelMonitorsItem(item)
        rsp = {}        
        rsp['average'] = struct.unpack('<H', response[0x4:0x6])[0]
        rsp['min'] = struct.unpack('<H', response[0x6:0x8])[0]
        rsp['max'] = struct.unpack('<H', response[0x8:10])[0]        
        return rsp

    def SetOpticalMonitorTriggerSource(self, trigger_source, interval):
        request = b'\x0c\x00\x0a\x02\x04\x00\x00\x00' + \
                  struct.pack('B', trigger_source) + \
                  struct.pack('B', interval) + b'\x00\x00'
        return self.api(request)

    def GetOpticalMonitorTriggerSource(self):
        request = b'\x08\x00\x0b\x02\x08\x00\x00\x00'
        return self.api(request)
    
    def get_OpticalMonitorTriggerSource(self):
        response = self.GetOpticalMonitorTriggerSource()
        rsp = {}        
        rsp['trigger_source'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['interval'] = struct.unpack('B', response[0x5:0x6])[0]
        return rsp
        
    # def GetLineOpticalChannelMonitorsAll(self):
    #     request = b'\x08\x00\x41\x01\xac\x00\x00\x00'
    #     return self.api(request)
    
    # def get_LineOpticalChannelMonitorsAll(self):
    #     response = self.GetLineOpticalChannelMonitorsAll()
    #     rsp = {}
    #     rsp['q_average'] = struct.unpack('<H', response[0x4:0x6])[0]
    #     rsp['q_min'] = struct.unpack('<H', response[0x6:0x8])[0]
    #     rsp['q_max'] = struct.unpack('<H', response[0x8:0xa])[0]        
    #     rsp['cd_average'] = struct.unpack('<i', response[0xa:0xe])[0]
    #     rsp['cd_min'] = struct.unpack('<i', response[0xe:0x12])[0]
    #     rsp['cd_max'] = struct.unpack('<i', response[0x12:0x16])[0]        
    #     rsp['dgd_average'] = struct.unpack('<H', response[0x16:0x18])[0]
    #     rsp['dgd_min'] = struct.unpack('<H', response[0x18:0x1a])[0]
    #     rsp['dgd_max'] = struct.unpack('<H', response[0x1a:0x1c])[0]        
    #     rsp['sopmd_average'] = struct.unpack('<H', response[0x1c:0x1e])[0]
    #     rsp['sopmd_min'] = struct.unpack('<H', response[0x1e:0x20])[0]
    #     rsp['sopmd_max'] = struct.unpack('<H', response[0x20:0x22])[0]        
    #     rsp['pdl_average'] = struct.unpack('<H', response[0x22:0x24])[0]
    #     rsp['pdl_min'] = struct.unpack('<H', response[0x24:0x26])[0]
    #     rsp['pdl_max'] = struct.unpack('<H', response[0x26:0x28])[0]        
    #     rsp['osnr_average'] = struct.unpack('<H', response[0x28:0x2a])[0]
    #     rsp['osnr_min'] = struct.unpack('<H', response[0x2a:0x2c])[0]
    #     rsp['osnr_max'] = struct.unpack('<H', response[0x2c:0x2e])[0]
    #     rsp['esnr_average'] = struct.unpack('<H', response[0x2e:0x30])[0]
    #     rsp['esnr_min'] = struct.unpack('<H', response[0x30:0x32])[0]
    #     rsp['esnr_max'] = struct.unpack('<H', response[0x32:0x34])[0]        
    #     rsp['cfo_average'] = struct.unpack('<h', response[0x34:0x36])[0]
    #     rsp['cfo_min'] = struct.unpack('<h', response[0x36:0x38])[0]
    #     rsp['cfo_max'] = struct.unpack('<h', response[0x38:0x3a])[0]
    #     rsp['evm_average'] = struct.unpack('<H', response[0x3a:0x3c])[0]
    #     rsp['evm_min'] = struct.unpack('<H', response[0x3c:0x3e])[0]
    #     rsp['evm_max'] = struct.unpack('<H', response[0x3e:0x40])[0]
    #     rsp['sop_average'] = struct.unpack('<H', response[0x40:0x42])[0]
    #     rsp['sop_min'] = struct.unpack('<H', response[0x42:0x44])[0]
    #     rsp['sop_max'] = struct.unpack('<H', response[0x44:0x46])[0]        
    #     rsp['mer_average'] = struct.unpack('<H', response[0x46:0x48])[0]
    #     rsp['mer_min'] = struct.unpack('<H', response[0x48:0x4a])[0]
    #     rsp['mer_max'] = struct.unpack('<H', response[0x4a:0x4c])[0]
    #     rsp['rx_angle_average_h'] = struct.unpack('<h', response[0x4c:0x4e])[0]
    #     rsp['rx_angle_min_h'] = struct.unpack('<h', response[0x4e:0x50])[0]
    #     rsp['rx_angle_max_h'] = struct.unpack('<h', response[0x50:0x52])[0]
    #     rsp['rx_angle_average_v'] = struct.unpack('<h', response[0x52:0x54])[0]
    #     rsp['rx_angle_min_v'] = struct.unpack('<h', response[0x54:0x56])[0]
    #     rsp['rx_angle_max_v'] = struct.unpack('<h', response[0x56:0x58])[0]        
    #     rsp['rx_gain_mism_average_h'] = struct.unpack('<h', response[0x58:0x5a])[0]
    #     rsp['rx_gain_mism_min_h'] = struct.unpack('<h', response[0x5a:0x5c])[0]
    #     rsp['rx_gain_mism_max_h'] = struct.unpack('<h', response[0x5c:0x5e])[0]
    #     rsp['rx_gain_mism_average_v'] = struct.unpack('<h', response[0x5e:0x60])[0]
    #     rsp['rx_gain_mism_min_v'] = struct.unpack('<h', response[0x60:0x62])[0]
    #     rsp['rx_gain_mism_max_v'] = struct.unpack('<h', response[0x62:0x64])[0]
    #     rsp['rx_skew_average_h'] = struct.unpack('<h', response[0x64:0x66])[0]
    #     rsp['rx_skew_min_h'] = struct.unpack('<h', response[0x66:0x68])[0]
    #     rsp['rx_skew_max_h'] = struct.unpack('<h', response[0x68:0x6a])[0]
    #     rsp['rx_skew_average_v'] = struct.unpack('<h', response[0x6a:0x6c])[0]
    #     rsp['rx_skew_min_v'] = struct.unpack('<h', response[0x6c:0x6e])[0]
    #     rsp['rx_skew_max_v'] = struct.unpack('<h', response[0x6e:0x70])[0]        
    #     rsp['rx_dc_average_h'] = struct.unpack('<h', response[0x70:0x72])[0]
    #     rsp['rx_dc_min_h'] = struct.unpack('<h', response[0x72:0x74])[0]
    #     rsp['rx_dc_max_h'] = struct.unpack('<h', response[0x74:0x76])[0]
    #     rsp['rx_dc_average_v'] = struct.unpack('<h', response[0x76:0x78])[0]
    #     rsp['rx_dc_min_v'] = struct.unpack('<h', response[0x78:0x7a])[0]
    #     rsp['rx_dc_max_v'] = struct.unpack('<h', response[0x7a:0x7c])[0]        
    #     rsp['tx_angle_average_h'] = struct.unpack('<h', response[0x7c:0x7e])[0]
    #     rsp['tx_angle_min_h'] = struct.unpack('<h', response[0x7e:0x80])[0]
    #     rsp['tx_angle_max_h'] = struct.unpack('<h', response[0x80:0x82])[0]
    #     rsp['tx_angle_average_v'] = struct.unpack('<h', response[0x82:0x84])[0]
    #     rsp['tx_angle_min_v'] = struct.unpack('<h', response[0x84:0x86])[0]
    #     rsp['tx_angle_max_v'] = struct.unpack('<h', response[0x86:0x88])[0]        
    #     rsp['tx_gain_mism_average_h'] = struct.unpack('<h', response[0x88:0x8a])[0]
    #     rsp['tx_gain_mism_min_h'] = struct.unpack('<h', response[0x8a:0x8c])[0]
    #     rsp['tx_gain_mism_max_h'] = struct.unpack('<h', response[0x8c:0x8e])[0]
    #     rsp['tx_gain_mism_average_v'] = struct.unpack('<h', response[0x8e:0x90])[0]
    #     rsp['tx_gain_mism_min_v'] = struct.unpack('<h', response[0x90:0x92])[0]
    #     rsp['tx_gain_mism_max_v'] = struct.unpack('<h', response[0x92:0x94])[0]
    #     rsp['tx_skew_average_h'] = struct.unpack('<h', response[0x94:0x96])[0]
    #     rsp['tx_skew_min_h'] = struct.unpack('<h', response[0x96:0x98])[0]
    #     rsp['tx_skew_max_h'] = struct.unpack('<h', response[0x98:0x9a])[0]
    #     rsp['tx_skew_average_v'] = struct.unpack('<h', response[0x9a:0x9c])[0]
    #     rsp['tx_skew_min_v'] = struct.unpack('<h', response[0x9c:0x9e])[0]
    #     rsp['tx_skew_max_v'] = struct.unpack('<h', response[0x9e:0xa0])[0]                
    #     rsp['tx_dc_average_h'] = struct.unpack('<h', response[0xa0:0xa2])[0]
    #     rsp['tx_dc_min_h'] = struct.unpack('<h', response[0xa2:0xa4])[0]
    #     rsp['tx_dc_max_h'] = struct.unpack('<h', response[0xa4:0xa6])[0]
    #     rsp['tx_dc_average_v'] = struct.unpack('<h', response[0xa6:0xa8])[0]
    #     rsp['tx_dc_min_v'] = struct.unpack('<h', response[0xa8:0xaa])[0]
    #     rsp['tx_dc_max_v'] = struct.unpack('<h', response[0xaa:0xac])[0]     
    #     return rsp

    def get_line_egress_high_sr_lane_skew(self, lane):
        response = self.GetLineEgressHighSrLaneSkew(lane)
        return struct.unpack('<h', response[4:6])[0] / (64*3)

    def set_line_egress_high_sr_lane_skew(self, lane, skew):
        skew_api = int(skew * (64*3))
        return self.SetLineEgressHighSrLaneSkew(lane,skew_api)

    def SetLineEgressLowSrLaneSkew(self, lane, skew):
        request = b'\x10\x00\x20\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<h', skew) + b'\x00'*5
        return self.api(request)

    def GetLineEgressLowSrLaneSkew(self, lane):
        request = b'\x0c\x00\x21\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def set_line_egress_low_sr_lane_skew(self, lane, skew):
        skew_api = int(skew * (2**9))
        return self.SetLineEgressLowSrLaneSkew(lane,skew_api)
        # request = b'\x10\x00\x20\x01\x04\x00\x00\x00' + \
        #           struct.pack('B', lane) + \
        #           struct.pack('<h', skew_api) + b'\x00' * 5
        # return self.api(request)

    def get_line_egress_low_sr_lane_skew(self, lane):
        response = self.GetLineEgressLowSrLaneSkew(lane)
        return struct.unpack('<h', response[4:6])[0] / (2**9)
        #return struct.unpack('<h', response[4:6])[0]

    def SetLineEgressLowSrLaneAttenuation(self, lane, attenuation):
        request = b'\x0c\x00\x28\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<H', attenuation) + b'\x00'*1
        return self.api(request)

    def GetLineEgressLowSrLaneAttenuation(self, lane):
        request = b'\x0c\x00\x29\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_line_egress_low_sr_lane_attenuation(self, lane):
        response = self.GetLineEgressLowSrLaneAttenuation(lane)
        return struct.unpack('<H', response[4:6])[0] / (2**16)
        #return struct.unpack('<H', response[4:6])[0]

    def SetLineEgressLowSrFilterCoefficients(self, lane, coefs):
        request = b'\x18\x00\x1c\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<7h', *coefs) + b'\x00'
        print('SetLineEgressLowSrFilterCoefficients:{}'.format(request))
        return self.api(request)

    def GetLineEgressLowSrFilterCoefficients(self, lane):
        request = b'\x0c\x00\x1d\x01\x14\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_LineEgressLowSrFilterCoefficients(self, lane):
        response = self.GetLineEgressLowSrFilterCoefficients(lane)
        return struct.unpack('<7h', response[4:18])

    # def SetLineEgressHighSrPreEmphasis(self, lane, coefficients, enable):
    #     request = b'\x48\x00\x24\x01\x04\x00\x00\x00' + \
    #               struct.pack('B', lane) + \
    #               struct.pack('%sb'%len(coefficients), *coefficients) + \
    #               struct.pack('B', enable) + b'\x00\x00'
    #     return self.api(request)

    def SetLineEgressHighSrPreEmphasis(self, lane, coefficients, enable):
        request = b'\x48\x00\x24\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('60B', *coefficients) + \
                  struct.pack('B', enable) + b'\x00\x00'
        return self.api(request)

    def GetLineEgressHighSrPreEmphasis(self, lane):
        request = b'\x0c\x00\x25\x01\x44\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_line_egress_high_sr_preemphasis(self, lane):
        response = self.GetLineEgressHighSrPreEmphasis(lane)
        rsp = {}
        rsp['coefficients'] = struct.unpack('60b', response[4:64])
        rsp['enable'] = struct.unpack('B', response[64:65])[0]
        return rsp

    def ControlTask(self, bRoutineSelect, bAction):
            request = b'\x10\x00\x02\x00\x08\x00\x00\x00' + \
                    struct.pack('B', bRoutineSelect) + \
                    struct.pack('B', bAction) + b'\x00\x00\00\00\00\00'
            # return self.api(request)
            response = self.api(request)
            rsp = {}
            rsp['bState'] = struct.unpack('B', response[4:5])[0]
            return rsp            

    def SetLineIngressSkew(self, polarization, skew_phase_i):
        request = b'\x0c\x00\x2e\x01\x04\x00\x00\x00' + \
                  struct.pack('B', polarization) + \
                  struct.pack('<h', skew_phase_i) + b'\x00'
        return self.api(request)

    def GetLineIngressSkew(self, polarization):
        request = b'\x0c\x00\x2f\x01\x08\x00\x00\x00' + \
                  struct.pack('B', polarization) + b'\x00\x00\x00'
        return self.api(request)

    def get_line_ingress_skew(self, polarization):
        response = self.GetLineIngressSkew(polarization)
        return struct.unpack('<h', response[4:6])[0]

    def SetHostIngressLanePolarity(self, polarity):
        request = b'\x0c\x00\x10\x01\x04\x00\x00\x00' + \
                  struct.pack('b', polarity) + b'\x00\x00\x00'
        return self.api(request)

    def GetHostIngressLanePolarity(self):
        request = b'\x08\x00\x11\x01\x08\x00\x00\x00'
        return self.api(request)

    def get_HostIngressLanePolarity(self):
        response = self.GetHostIngressLanePolarity()
        return struct.unpack('B', response[0x4:0x5])[0]

    def SetHostEgressLanePolarity(self, polarity):
        request = b'\x0c\x00\x0C\x01\x04\x00\x00\x00' + \
                  struct.pack('B', polarity) + b'\x00\x00\x00'
        return self.api(request)

    def GetHostEgressLanePolarity(self):
        request = b'\x08\x00\x0d\x01\x08\x00\x00\x00'
        return self.api(request)

    def get_HostEgressLanePolarity(self):
        response = self.GetHostEgressLanePolarity()
        return struct.unpack('B', response[0x4:0x5])[0]

    def SetHostIngressLaneMute(self, dual, mute):
        request = b'\x0c\x00\x14\x01\x04\x00\x00\x00' + \
                  struct.pack('B', dual) + \
                  struct.pack('B', mute) + b'\x00\x00'
        return self.api(request)

    def GetHostIngressLaneMute(self, dual):
        request = b'\x0c\x00\x15\x01\x08\x00\x00\x00' + \
                  struct.pack('B', dual) + b'\x00\x00\x00'
        return self.api(request)

    def get_HostIngressLaneMute(self, dual):
        response = self.GetHostIngressLaneMute(dual)
        return struct.unpack('B', response[0x4:0x5])[0]
    
    def SetLineEgressLaneMute(self, lane, mute):
        request = b'\x0c\x00\x2c\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('B', mute) + b'\x00\x00'
        return self.api(request)

    def GetLineEgressLaneMute(self, lane):
        request = b'\x0c\x00\x2d\x01\x08\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_LineEgressLaneMute(self, lane):
        response = self.GetLineEgressLaneMute(lane)
        return struct.unpack('B', response[0x4:0x5])[0]
    
    def SetHostIngressFilterCoefficients(self, lane, coefficients, low_eye, high_eye):
        request = b'\x14\x00\x12\x01\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  struct.pack('<3h', *coefficients) + \
                  struct.pack('<H', low_eye) + \
                  struct.pack('<H', high_eye) + b'\x00'
        return self.api(request)
    
    def GetHostIngressFilterCoefficients(self, lane):
        request = b'\x0c\x00\x13\x01\x10\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_HostIngressFilterCoefficients(self, lane):
        response = self.GetHostIngressFilterCoefficients(lane)
        rsp = {}
        rsp['coefficients'] = struct.unpack('<3h', response[0x4:0xa])
        rsp['low_eye'] = struct.unpack('<H', response[0xa:0xc])[0]
        rsp['high_eye'] = struct.unpack('<H', response[0xc:0xe])[0]
        return rsp

    def Echo(self, data):
        request = struct.pack('<H', len(data) + 8) + \
                  b'\x01\x00' + \
                  struct.pack('<H', len(data) + 4) + \
                  b'\x00\x00' + \
                  data
        return self.api(request)

    def GetChipId(self):
        request = b'\x08\x00\xe5\x01\x08\x00\x00\x00'
        return self.api(request)

    def get_chip_id(self):
        response = self.GetChipId()
        rsp = {}
        rsp['chip_id'] = hex(struct.unpack('B', response[0x4:0x5])[0])
        return rsp

    def ReadFirmwareInformation(self):
        request = b'\x08\x00\xe1\x01\x2c\x00\x00\x00'
        return self.api(request)

    def read_firmware_information(self):
        response = self.ReadFirmwareInformation()
        rsp = {}
        rsp['dFirmwareVersion'] = hex(struct.unpack('<I', response[0x4:0x8])[0])
        rsp['aGitHash'] = response[0x8:0x14]
        rsp['aCpiosGitHash'] = response[0x14:0x20]
        rsp['aRm'] = hex(struct.unpack('<I', response[0x20:0x24])[0])
        return rsp

    def SetHostUnframedTestPatternGeneratorConfig(self, dual, prbs_type_1, prbs_tye_2, enable):
        request = b'\x0c\x00\x6d\x01\x04\x00\x00\x00' + \
                  struct.pack('B', dual) + \
                  struct.pack('B', prbs_type_1) + \
                  struct.pack('B', prbs_tye_2) + \
                  struct.pack('B', enable)
        return self.api(request)
    
    def SetLineSdfecUnframedTestPatternGeneratorConfig(self, pattern, *seed, enable):
        request = b'\x54\x00\x84\x01\x04\x00\x00\x00' + \
                  struct.pack('<Q', pattern) + \
                  struct.pack('%sb'%len(seed), *seed) + \
                  struct.pack('B', enable) + \
                  b'\x00\x00\x00'
        return self.api(request)
    
    def GetLineSdfecUnframedTestPatternGeneratorConfig(self):
        request = b'\x08\x00\x85\x01\x50\x00\x00\x00'
        return self.api(request)

    def get_linesdfecunframedtestpatterngeneratorconfig(self):
        response = self.GetLineSdfecUnframedTestPatternGeneratorConfig()
        rsp = {}
        rsp['pattern'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['seed'] = struct.unpack('<64B', response[0xc:0x4c])[0]
        rsp['enable'] = struct.unpack('B', response[0x4c:0x4d])[0]
        return rsp
    
    def GetHostUnframedTestPatternGeneratorConfig(self, dual):
        request = b'\x0c\x00\x6e\x01\x08\x00\x00\x00' + \
                  struct.pack('B', dual) + b'\x00\x00\x00'
        return self.api(request)

    def SetHostUnframedTestPatternCheckerConfig(self, dual, prbs_type_1, prbs_tye_2, enable):
        request = b'\x0c\x00\x6f\x01\x04\x00\x00\x00' + \
                  struct.pack('B', dual) + \
                  struct.pack('B', prbs_type_1) + \
                  struct.pack('B', prbs_tye_2) + \
                  struct.pack('B', enable)
        return self.api(request)
    
    def GetHostUnframedTestPatternCheckerConfig(self, dual):
        request = b'\x0c\x00\x70\x01\x08\x00\x00\x00' + \
                  struct.pack('B', dual) + b'\x00\x00\x00'
        return self.api(request)

    def GetHostUnframedTestPatternCheckerStatistics(self, lane):
        request = b'\x0c\x00\x75\x01\x14\x00\x00\x00' + \
                  struct.pack('B', lane) + \
                  b'\x00\x00\00'
        return self.api(request)

    def get_hostunframedtestpatterncheckerstatistics(self, lane):
        response = self.GetHostUnframedTestPatternCheckerStatistics(lane)
        rsp = {}
        rsp['accum_prbs_bit_count'] = struct.unpack('<Q', response[0x4:0xc])[0]
        rsp['accum_prbs_error_count'] = struct.unpack('<I', response[0xc:0x10])[0]
        rsp['sync'] = struct.unpack('B', response[0x10:0x11])[0]
        rsp['saturate'] = struct.unpack('B', response[0x11:0x12])[0]
        return rsp

    def GetFlexOAlarms(self, channel):
        request = b'\x0c\x00\x63\x01\x0C\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  b'\x00\x00\00'
        return self.api(request)

    def get_FlexOAlarms(self, channel):
        response = self.GetFlexOAlarms(channel)
        rsp = {}
        rsp['flexo_dlol'] = struct.unpack('B', response[0x4:0x5])[0]
        rsp['flexo_dlom'] = struct.unpack('B', response[0x5:0x6])[0]
        rsp['flexo_dloflom'] = struct.unpack('B', response[0x6:0x7])[0]
        rsp['flexo_drdi'] = struct.unpack('B', response[0x7:0x8])[0]
        rsp['flexo_dgidm'] = struct.unpack('B', response[0x8:0x9])[0]
        rsp['flexo_dpmm'] = struct.unpack('B', response[0x9:0xa])[0]
        return rsp 

    def GetOtnAlarms(self, channel, direction):
        request = b'\x0c\x00\x5F\x01\x0C\x00\x00\x00' + \
                  struct.pack('B', channel) + \
                  struct.pack('B', direction) + \
                  b'\x00\x00'
        return self.api(request)

    def get_OtnAlarms(self, channel, direction):
        response = self.GetOtnAlarms(channel, direction)
        rsp = {}
        rsp['otu_dloflane_bus'] = struct.unpack('<I', response[0x4:0x8])[0]
        rsp['otu_dlol'] = struct.unpack('B', response[0x8:0x9])[0]
        rsp['otu_dlof'] = struct.unpack('B', response[0x9:0xa])[0]
        rsp['otu_dlom'] = struct.unpack('B', response[0xa:0xb])[0]
        return rsp        

    def SetLineIngressFleCdRange(self, min_cd, max_cd):
        request = b'\x10\x00\x38\x01\x04\x00\x00\x00' + \
                  struct.pack('<i', min_cd) + \
                  struct.pack('<i', max_cd)
        return self.api(request)
    
    def GetLineIngressFleCdRange(self):
        request = b'\x08\x00\x39\x01\x0c\x00\x00\x00'
        return self.api(request)

    def get_LineIngressFleCdRange(self):
        response = self.GetLineIngressFleCdRange()
        rsp = {}
        rsp['min_cd'] = struct.unpack('<i', response[4:8])[0]
        rsp['max_cd'] = struct.unpack('<i', response[8:0xc])[0]
        return rsp 

    def ReStartLineIngressDsp(self, action):
        request = b'\x0c\x00\xf5\x01\x04\x00\x00\x00' + \
                  struct.pack('B', action) + b'\x00\x00\x00'
        return self.api(request)

    def RelinkHostEgress(self, lane):
        request = b'\x0c\x00\xF6\x00\x04\x00\x00\x00' + \
                  struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def ResetTransceiver(self, path):
        request = b'\x0c\x00\xF4\x01\x04\x00\x00\x00' + \
                  struct.pack('B', path) + b'\x00\x00\x00'
        return self.api(request)

    def TriggerMonitors(self):
        request = b'\x08\x00\x6c\x01\x04\x00\x00\x00'
        return self.api(request)
    
    def SetPerformanceMonitorTriggerSource(self, trigger_source):
        request = b'\x0c\x00\x6a\x01\x04\x00\x00\x00' + struct.pack('B', trigger_source) + b'\x00\x00\x00'
        return self.api(request)

    def GetPerformanceMonitorTriggerSource(self):
        request = b'\x08\x00\x6b\x01\x08\x00\x00\x00'
        return self.api(request)

    def GetLineIngressDspStatus(self):
        request = b'\x08\x00\x3f\x01\x1c\x00\x00\x00'
        return self.api(request)

    def get_line_ingress_status(self):
        response = self.GetLineIngressDspStatus()
        rsp = {}
        rsp['amplitude_hi'] = struct.unpack('<H', response[4:6])[0] / (2**15)
        rsp['amplitude_hq'] = struct.unpack('<H', response[6:8])[0] / (2**15)
        rsp['amplitude_vi'] = struct.unpack('<H', response[8:10])[0] / (2**15)
        rsp['amplitude_vq'] = struct.unpack('<H', response[10:12])[0] / (2**15)
        #     rsp['mse_hi'] = 10*math.log10(struct.unpack('<H',
        #                                          response[12:14])[0] / (2**11))
        #     rsp['mse_hq'] = 10*math.log10(struct.unpack('<H',
        #                                          response[14:16])[0] / (2**11))
        #     rsp['mse_vi'] = 10*math.log10(struct.unpack('<H',
        #                                          response[16:18])[0] / (2**11))
        #     rsp['mse_vq'] = 10*math.log10(struct.unpack('<H',
        #                                          response[18:20])[0] / (2**11))
        n = struct.unpack('<H', response[12:14])[0] / (2**11)
        if n > 0:
            rsp['mse_hi'] = 10*math.log10(n)
        else:
            rsp['mse_hi'] = 0
            
        n = struct.unpack('<H', response[14:16])[0] / (2**11)
        if n > 0:
            rsp['mse_hq'] = 10*math.log10(n)
        else:
            rsp['mse_hq'] = 0
            
        n = struct.unpack('<H', response[16:18])[0] / (2**11)
        if n > 0:
            rsp['mse_vi'] = 10*math.log10(n)
        else:
            rsp['mse_vi'] = 0
            
        n = struct.unpack('<H', response[18:20])[0] / (2**11)
        if n > 0:
            rsp['mse_vq'] = 10*math.log10(n)
        else:
            rsp['mse_vq'] = 0
                        
        rsp['cg_h'] = struct.unpack('b', response[20:21])[0]
        rsp['cg_v'] = struct.unpack('b', response[21:22])[0]
        rsp['evm_h'] = struct.unpack('<H', response[22:24])[0]
        rsp['evm_v'] = struct.unpack('<H', response[24:26])[0]
        return rsp 
    
    def get_lineingressstatus(self):
        response = self.GetLineIngressDspStatus()
        rsp = {}
        rsp['amplitude_hi'] = struct.unpack('<H', response[4:6])[0] / (2**15)
        rsp['amplitude_hq'] = struct.unpack('<H', response[6:8])[0] / (2**15)
        rsp['amplitude_vi'] = struct.unpack('<H', response[8:10])[0] / (2**15)
        rsp['amplitude_vq'] = struct.unpack('<H', response[10:12])[0] / (2**15)
        rsp['mse_hi'] = struct.unpack('<H',
                                             response[12:14])[0] / (2**11)
        rsp['mse_hq'] = struct.unpack('<H',
                                             response[14:16])[0] / (2**11)
        rsp['mse_vi'] = struct.unpack('<H',
                                             response[16:18])[0] / (2**11)
        rsp['mse_vq'] = struct.unpack('<H',
                                             response[18:20])[0] / (2**11)
        rsp['cg_h'] = struct.unpack('b', response[20:21])[0]
        rsp['cg_v'] = struct.unpack('b', response[21:22])[0]
        rsp['evm_h'] = struct.unpack('<H', response[22:24])[0]
        rsp['evm_v'] = struct.unpack('<H', response[24:26])[0]
        return rsp 
    
    def get_ism_status(self):
        regv = self.read_register(0x800002d0)
        return self.read_register(regv | 0x10000000)
    
    def GetFramerTab(self):
        FramerTab = []
        RegVal = self._b.mdio_read(0x9003)
        for i in range(4):
            if (RegVal>>(i * 4)) & 0xF:
                FramerTab.append(1)
            else:
                FramerTab.append(0)
        return FramerTab

    def ber(self):
        FramerTab = self.GetFramerTab()
        
        accum_corrected_error_count = 0
        accum_bit_count = 0
        ucb = 0
        for i in range(4):
            if FramerTab[i] == 1:
                Statistics = self.get_error_correction_statistics(i, 1)
                accum_corrected_error_count = accum_corrected_error_count + Statistics['accum_corrected_error_count']
                accum_bit_count = accum_bit_count + Statistics['accum_bit_count']
                ucb = ucb + Statistics['accum_uncorrected_codeword_count']

        rsp = {}
        rsp['pre-fec-ber'] = accum_corrected_error_count / accum_bit_count
        rsp['post-fec-cwc'] = ucb
        return rsp

    def PRBS_ber(self, lane):
        data_lane = self.get_hostunframedtestpatterncheckerstatistics(lane)
        rsp = {}
        rsp['PRBS_bit_error'] = data_lane['accum_prbs_error_count'] / data_lane['accum_prbs_bit_count']
        rsp['PRBS_Sync.'] = data_lane['sync']
        rsp['PRBS_Saturate'] = data_lane['saturate']
        return rsp

    def PreFECber(self, direction):
        self.TriggerMonitors()
        time.sleep(1)
        ch1_id = self.get_ch1_id()
        ch2_id = self.get_ch2_id()                
        print(ch1_id, ch2_id)
        ch1 = self.get_error_correction_statistics(ch1_id, direction)
        ch2 = self.get_error_correction_statistics(ch2_id, direction)        
        rsp = {}
        rsp['pre-fec-ber'] = (ch1['accum_corrected_error_count'] + 
                ch2['accum_corrected_error_count']) / (ch1['accum_bit_count'] + 
                ch2['accum_bit_count'])
        rsp['post-fec-cwc'] = (ch1['accum_uncorrected_codeword_count'] +
                ch2['accum_uncorrected_codeword_count'])
        return rsp

    def RunDiagnosticUnitCapture(self, signal_source):
        request = b'\x0c\x00\xd9\x01\x04\x00\x00\x00' + struct.pack('B', signal_source) + b'\x00\x00\x00'
        return self.api(request)

    def GetDiagnosticUnitCaptureData(self):
        request = b'\x08\x00\xda\x01\x88\x01\x00\x00'
        return self.api(request)

    def get_DiagnosticUnitCaptureData(self):
        response = self.GetDiagnosticUnitCaptureData()
        rsp = {}
        rsp['valid_data_elements'] = struct.unpack('B', response[4:5])[0]
        rsp['remaining_pages'] = struct.unpack('B', response[5:6])[0]
        rsp['remaining_cycles'] = struct.unpack('<H', response[6:8])[0]        
        #rsp['data'] = struct.unpack('<96I', response[8:0x188])
        rsp['data'] = struct.unpack('<96I', response[8:])
        return rsp 

    def ReadLinePowerSupply(self, lane):
        request = b'\x0c\x00\xf9\x00\xbc\x00\x00\x00' + struct.pack('B', lane) + b'\x00\x00\x00'
        return self.api(request)

    def get_ReadLinePowerSupply(self, lane):
        response = self.ReadLinePowerSupply(lane)
        rsp = {}
        rsp['rx_vdda'] = struct.unpack('<6H', response[0x4:0x10])
        rsp['rx_vssa'] = struct.unpack('<10H', response[0x10:0x24])
        rsp['rx_net1'] = struct.unpack('<12H', response[0x24:0x3c])       
        rsp['rx_net2'] = struct.unpack('<12H', response[0x3c:0x54])       
        rsp['rx_net3'] = struct.unpack('<12H', response[0x54:0x6c])       
        rsp['rx_net4'] = struct.unpack('<12H', response[0x6c:0x84])                
        rsp['tx_vdda_h'] = struct.unpack('<H', response[0x84:0x86])[0]        
        rsp['tx_vddd_h'] = struct.unpack('<H', response[0x86:0x88])[0]        
        rsp['tx_vdda_v'] = struct.unpack('<H', response[0x88:0x8a])[0]        
        rsp['tx_vddd_v'] = struct.unpack('<H', response[0x8a:0x8c])[0]        
        rsp['tx_net1'] = struct.unpack('<12H', response[0x8c:0xa4])        
        rsp['tx_net2'] = struct.unpack('<12H', response[0xa4:0xbc])        
        return rsp 

    def GetTemperature(self, sensor_id_0, sensor_id_1, sensor_id_2, sensor_id_3):
        request = b'\x0c\x00\xe6\x01\x14\x00\x00\x00' + \
                struct.pack('B', sensor_id_0) + \
                struct.pack('B', sensor_id_1) + \
                struct.pack('B', sensor_id_2) + \
                struct.pack('B', sensor_id_3)
        return self.api(request)

    def get_GetTemperature(self, sensor_id_0, sensor_id_1, sensor_id_2, sensor_id_3):
        response = self.GetTemperature(sensor_id_0, sensor_id_1, sensor_id_2, sensor_id_3)
        rsp = {}
        rsp['temperature_id_0'] = struct.unpack('<i', response[0x4:0x8])[0]
        rsp['temperature_id_1'] = struct.unpack('<i', response[0x8:0xc])[0]
        rsp['temperature_id_2'] = struct.unpack('<i', response[0xc:0x10])[0]
        rsp['temperature_id_3'] = struct.unpack('<i', response[0x10:0x14])[0]
        return rsp 

    def read_host_top_level_rule(self, index):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)
        if index % 2:
            val = val >> 16 & 0xFFFF
        else:
            val = val & 0xFFFF
        return val

    def write_host_top_level_rule(self, index, data):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)   
        if index % 2:
            val = val & ~0xFFFF0000
            val = val | (data << 16)
        else:
            val = val & ~0x0000FFFF
            val = val | data 
        val = self.WriteRegister(address, val)

    def set_temp_read_enable(self, enable):
        if enable:
            self.write_host_top_level_rule(22, 0x0)
        else:
            self.write_host_top_level_rule(22, 0xFF)

        # first clear the updata all rules flag
        val = self.read_host_top_level_rule(0)
        val = (val & ~(0x3)) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # to be able to program F/W on the fly reset the acknowledge bits in F/W
        self.write_host_top_level_rule(24, val)
        
        val = self.read_host_top_level_rule(0)
        val = (val | 0x1) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # Wait for FW ACK
        # print("Wait for FW ACK")
        done = 0
        timeout = 30
        while 1:
            time.sleep(1)
            done = self.read_host_top_level_rule(24) & 0x1
            if done == 1:
                # print("Success\n")
                return True
                break
            timeout -= 1
            if timeout == 0:
                # print("\nERROR: timed out\n")
                return False
                break 

    def read_host_top_level_rule(self, index):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)
        if index % 2:
            val = val >> 16 & 0xFFFF
        else:
            val = val & 0xFFFF
        return val

    def write_host_top_level_rule(self, index, data):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)   
        if index % 2:
            val = val & ~0xFFFF0000
            val = val | (data << 16)
        else:
            val = val & ~0x0000FFFF
            val = val | data 
        val = self.WriteRegister(address, val)

    def set_temp_read_enable(self, enable):
        if enable:
            self.write_host_top_level_rule(22, 0x0)
        else:
            self.write_host_top_level_rule(22, 0xFF)

        # first clear the updata all rules flag
        val = self.read_host_top_level_rule(0)
        val = (val & ~(0x3)) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # to be able to program F/W on the fly reset the acknowledge bits in F/W
        self.write_host_top_level_rule(24, val)
        
        val = self.read_host_top_level_rule(0)
        val = (val | 0x1) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # Wait for FW ACK
        # print("Wait for FW ACK")
        done = 0
        timeout = 30
        while 1:
            time.sleep(1)
            done = self.read_host_top_level_rule(24) & 0x1
            if done == 1:
                # print("Success\n")
                return True
                break
            timeout -= 1
            if timeout == 0:
                # print("\nERROR: timed out\n")
                return False
                break 

    def read_host_top_level_rule(self, index):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)
        if index % 2:
            val = val >> 16 & 0xFFFF
        else:
            val = val & 0xFFFF
        return val

    def write_host_top_level_rule(self, index, data):
        address = int(0x1021b488 + (index/2)*4)
        val = self.read_register(address)   
        if index % 2:
            val = val & ~0xFFFF0000
            val = val | (data << 16)
        else:
            val = val & ~0x0000FFFF
            val = val | data 
        val = self.WriteRegister(address, val)

    def set_temp_read_enable(self, enable):
        if enable:
            self.write_host_top_level_rule(22, 0x0)
        else:
            self.write_host_top_level_rule(22, 0xFF)

        # first clear the updata all rules flag
        val = self.read_host_top_level_rule(0)
        val = (val & ~(0x3)) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # to be able to program F/W on the fly reset the acknowledge bits in F/W
        self.write_host_top_level_rule(24, val)
        
        val = self.read_host_top_level_rule(0)
        val = (val | 0x1) & 0xFFFF
        self.write_host_top_level_rule(0, val)

        # Wait for FW ACK
        # print("Wait for FW ACK")
        done = 0
        timeout = 30
        while 1:
            time.sleep(1)
            done = self.read_host_top_level_rule(24) & 0x1
            if done == 1:
                # print("Success\n")
                return True
                break
            timeout -= 1
            if timeout == 0:
                # print("\nERROR: timed out\n")
                return False
                break 

    def get_diagnostic_unit_capture_data(self):
        response = self.GetDiagnosticUnitCaptureData()
        rsp = {}
        rsp = {
             'Length' : (response[0] & 0xFF)|((response[1]<<8) & (0xFF<<8)),
             'Status' : (response[2] & 0xFF),
             'Info' : (response[3] & 0xFF),
             'valid_data_elements' : (response[4] & 0xFF),
             'remaining_pages' : (response[5] & 0xFF),
             'remaining_cycles' : (response[6] & 0xFF)|((response[7]<<8) & (0xFF<<8)),
             'data' : [   (response[8] & 0xFF)|((response[9]<<8) & (0xFF<<8))|((response[10]<<16) & (0xFF<<16))|((response[11]<<24) & (0xFF<<24)),
                          (response[12] & 0xFF)|((response[13]<<8) & (0xFF<<8))|((response[14]<<16) & (0xFF<<16))|((response[15]<<24) & (0xFF<<24)),
                          (response[16] & 0xFF)|((response[17]<<8) & (0xFF<<8))|((response[18]<<16) & (0xFF<<16))|((response[19]<<24) & (0xFF<<24)),
                          (response[20] & 0xFF)|((response[21]<<8) & (0xFF<<8))|((response[22]<<16) & (0xFF<<16))|((response[23]<<24) & (0xFF<<24)),
                          (response[24] & 0xFF)|((response[25]<<8) & (0xFF<<8))|((response[26]<<16) & (0xFF<<16))|((response[27]<<24) & (0xFF<<24)),
                          (response[28] & 0xFF)|((response[29]<<8) & (0xFF<<8))|((response[30]<<16) & (0xFF<<16))|((response[31]<<24) & (0xFF<<24)),
                          (response[32] & 0xFF)|((response[33]<<8) & (0xFF<<8))|((response[34]<<16) & (0xFF<<16))|((response[35]<<24) & (0xFF<<24)),
                          (response[36] & 0xFF)|((response[37]<<8) & (0xFF<<8))|((response[38]<<16) & (0xFF<<16))|((response[39]<<24) & (0xFF<<24)),
                          (response[40] & 0xFF)|((response[41]<<8) & (0xFF<<8))|((response[42]<<16) & (0xFF<<16))|((response[43]<<24) & (0xFF<<24)),
                          (response[44] & 0xFF)|((response[45]<<8) & (0xFF<<8))|((response[46]<<16) & (0xFF<<16))|((response[47]<<24) & (0xFF<<24)),
                          (response[48] & 0xFF)|((response[49]<<8) & (0xFF<<8))|((response[50]<<16) & (0xFF<<16))|((response[51]<<24) & (0xFF<<24)),
                          (response[52] & 0xFF)|((response[53]<<8) & (0xFF<<8))|((response[54]<<16) & (0xFF<<16))|((response[55]<<24) & (0xFF<<24)),
                          (response[56] & 0xFF)|((response[57]<<8) & (0xFF<<8))|((response[58]<<16) & (0xFF<<16))|((response[59]<<24) & (0xFF<<24)),
                          (response[60] & 0xFF)|((response[61]<<8) & (0xFF<<8))|((response[62]<<16) & (0xFF<<16))|((response[63]<<24) & (0xFF<<24)),
                          (response[64] & 0xFF)|((response[65]<<8) & (0xFF<<8))|((response[66]<<16) & (0xFF<<16))|((response[67]<<24) & (0xFF<<24)),
                          (response[68] & 0xFF)|((response[69]<<8) & (0xFF<<8))|((response[70]<<16) & (0xFF<<16))|((response[71]<<24) & (0xFF<<24)),
                          (response[72] & 0xFF)|((response[73]<<8) & (0xFF<<8))|((response[74]<<16) & (0xFF<<16))|((response[75]<<24) & (0xFF<<24)),
                          (response[76] & 0xFF)|((response[77]<<8) & (0xFF<<8))|((response[78]<<16) & (0xFF<<16))|((response[79]<<24) & (0xFF<<24)),
                          (response[80] & 0xFF)|((response[81]<<8) & (0xFF<<8))|((response[82]<<16) & (0xFF<<16))|((response[83]<<24) & (0xFF<<24)),
                          (response[84] & 0xFF)|((response[85]<<8) & (0xFF<<8))|((response[86]<<16) & (0xFF<<16))|((response[87]<<24) & (0xFF<<24)),
                          (response[88] & 0xFF)|((response[89]<<8) & (0xFF<<8))|((response[90]<<16) & (0xFF<<16))|((response[91]<<24) & (0xFF<<24)),
                          (response[92] & 0xFF)|((response[93]<<8) & (0xFF<<8))|((response[94]<<16) & (0xFF<<16))|((response[95]<<24) & (0xFF<<24)),
                          (response[96] & 0xFF)|((response[97]<<8) & (0xFF<<8))|((response[98]<<16) & (0xFF<<16))|((response[99]<<24) & (0xFF<<24)),
                          (response[100] & 0xFF)|((response[101]<<8) & (0xFF<<8))|((response[102]<<16) & (0xFF<<16))|((response[103]<<24) & (0xFF<<24)),
                          (response[104] & 0xFF)|((response[105]<<8) & (0xFF<<8))|((response[106]<<16) & (0xFF<<16))|((response[107]<<24) & (0xFF<<24)),
                          (response[108] & 0xFF)|((response[109]<<8) & (0xFF<<8))|((response[110]<<16) & (0xFF<<16))|((response[111]<<24) & (0xFF<<24)),
                          (response[112] & 0xFF)|((response[113]<<8) & (0xFF<<8))|((response[114]<<16) & (0xFF<<16))|((response[115]<<24) & (0xFF<<24)),
                          (response[116] & 0xFF)|((response[117]<<8) & (0xFF<<8))|((response[118]<<16) & (0xFF<<16))|((response[119]<<24) & (0xFF<<24)),
                          (response[120] & 0xFF)|((response[121]<<8) & (0xFF<<8))|((response[122]<<16) & (0xFF<<16))|((response[123]<<24) & (0xFF<<24)),
                          (response[124] & 0xFF)|((response[125]<<8) & (0xFF<<8))|((response[126]<<16) & (0xFF<<16))|((response[127]<<24) & (0xFF<<24)),
                          (response[128] & 0xFF)|((response[129]<<8) & (0xFF<<8))|((response[130]<<16) & (0xFF<<16))|((response[131]<<24) & (0xFF<<24)),
                          (response[132] & 0xFF)|((response[133]<<8) & (0xFF<<8))|((response[134]<<16) & (0xFF<<16))|((response[135]<<24) & (0xFF<<24)),
                          (response[136] & 0xFF)|((response[137]<<8) & (0xFF<<8))|((response[138]<<16) & (0xFF<<16))|((response[139]<<24) & (0xFF<<24)),
                          (response[140] & 0xFF)|((response[141]<<8) & (0xFF<<8))|((response[142]<<16) & (0xFF<<16))|((response[143]<<24) & (0xFF<<24)),
                          (response[144] & 0xFF)|((response[145]<<8) & (0xFF<<8))|((response[146]<<16) & (0xFF<<16))|((response[147]<<24) & (0xFF<<24)),
                          (response[148] & 0xFF)|((response[149]<<8) & (0xFF<<8))|((response[150]<<16) & (0xFF<<16))|((response[151]<<24) & (0xFF<<24)),
                          (response[152] & 0xFF)|((response[153]<<8) & (0xFF<<8))|((response[154]<<16) & (0xFF<<16))|((response[155]<<24) & (0xFF<<24)),
                          (response[156] & 0xFF)|((response[157]<<8) & (0xFF<<8))|((response[158]<<16) & (0xFF<<16))|((response[159]<<24) & (0xFF<<24)),
                          (response[160] & 0xFF)|((response[161]<<8) & (0xFF<<8))|((response[162]<<16) & (0xFF<<16))|((response[163]<<24) & (0xFF<<24)),
                          (response[164] & 0xFF)|((response[165]<<8) & (0xFF<<8))|((response[166]<<16) & (0xFF<<16))|((response[167]<<24) & (0xFF<<24)),
                          (response[168] & 0xFF)|((response[169]<<8) & (0xFF<<8))|((response[170]<<16) & (0xFF<<16))|((response[171]<<24) & (0xFF<<24)),
                          (response[172] & 0xFF)|((response[173]<<8) & (0xFF<<8))|((response[174]<<16) & (0xFF<<16))|((response[175]<<24) & (0xFF<<24)),
                          (response[176] & 0xFF)|((response[177]<<8) & (0xFF<<8))|((response[178]<<16) & (0xFF<<16))|((response[179]<<24) & (0xFF<<24)),
                          (response[180] & 0xFF)|((response[181]<<8) & (0xFF<<8))|((response[182]<<16) & (0xFF<<16))|((response[183]<<24) & (0xFF<<24)),
                          (response[184] & 0xFF)|((response[185]<<8) & (0xFF<<8))|((response[186]<<16) & (0xFF<<16))|((response[187]<<24) & (0xFF<<24)),
                          (response[188] & 0xFF)|((response[189]<<8) & (0xFF<<8))|((response[190]<<16) & (0xFF<<16))|((response[191]<<24) & (0xFF<<24)),
                          (response[192] & 0xFF)|((response[193]<<8) & (0xFF<<8))|((response[194]<<16) & (0xFF<<16))|((response[195]<<24) & (0xFF<<24)),
                          (response[196] & 0xFF)|((response[197]<<8) & (0xFF<<8))|((response[198]<<16) & (0xFF<<16))|((response[199]<<24) & (0xFF<<24)),
                          (response[200] & 0xFF)|((response[201]<<8) & (0xFF<<8))|((response[202]<<16) & (0xFF<<16))|((response[203]<<24) & (0xFF<<24)),
                          (response[204] & 0xFF)|((response[205]<<8) & (0xFF<<8))|((response[206]<<16) & (0xFF<<16))|((response[207]<<24) & (0xFF<<24)),
                          (response[208] & 0xFF)|((response[209]<<8) & (0xFF<<8))|((response[210]<<16) & (0xFF<<16))|((response[211]<<24) & (0xFF<<24)),
                          (response[212] & 0xFF)|((response[213]<<8) & (0xFF<<8))|((response[214]<<16) & (0xFF<<16))|((response[215]<<24) & (0xFF<<24)),
                          (response[216] & 0xFF)|((response[217]<<8) & (0xFF<<8))|((response[218]<<16) & (0xFF<<16))|((response[219]<<24) & (0xFF<<24)),
                          (response[220] & 0xFF)|((response[221]<<8) & (0xFF<<8))|((response[222]<<16) & (0xFF<<16))|((response[223]<<24) & (0xFF<<24)),
                          (response[224] & 0xFF)|((response[225]<<8) & (0xFF<<8))|((response[226]<<16) & (0xFF<<16))|((response[227]<<24) & (0xFF<<24)),
                          (response[228] & 0xFF)|((response[229]<<8) & (0xFF<<8))|((response[230]<<16) & (0xFF<<16))|((response[231]<<24) & (0xFF<<24)),
                          (response[232] & 0xFF)|((response[233]<<8) & (0xFF<<8))|((response[234]<<16) & (0xFF<<16))|((response[235]<<24) & (0xFF<<24)),
                          (response[236] & 0xFF)|((response[237]<<8) & (0xFF<<8))|((response[238]<<16) & (0xFF<<16))|((response[239]<<24) & (0xFF<<24)),
                          (response[240] & 0xFF)|((response[241]<<8) & (0xFF<<8))|((response[242]<<16) & (0xFF<<16))|((response[243]<<24) & (0xFF<<24)),
                          (response[244] & 0xFF)|((response[245]<<8) & (0xFF<<8))|((response[246]<<16) & (0xFF<<16))|((response[247]<<24) & (0xFF<<24)),
                          (response[248] & 0xFF)|((response[249]<<8) & (0xFF<<8))|((response[250]<<16) & (0xFF<<16))|((response[251]<<24) & (0xFF<<24)),
                          (response[252] & 0xFF)|((response[253]<<8) & (0xFF<<8))|((response[254]<<16) & (0xFF<<16))|((response[255]<<24) & (0xFF<<24)),
                          (response[256] & 0xFF)|((response[257]<<8) & (0xFF<<8))|((response[258]<<16) & (0xFF<<16))|((response[259]<<24) & (0xFF<<24)),
                          (response[260] & 0xFF)|((response[261]<<8) & (0xFF<<8))|((response[262]<<16) & (0xFF<<16))|((response[263]<<24) & (0xFF<<24)),
                          (response[264] & 0xFF)|((response[265]<<8) & (0xFF<<8))|((response[266]<<16) & (0xFF<<16))|((response[267]<<24) & (0xFF<<24)),
                          (response[268] & 0xFF)|((response[269]<<8) & (0xFF<<8))|((response[270]<<16) & (0xFF<<16))|((response[271]<<24) & (0xFF<<24)),
                          (response[272] & 0xFF)|((response[273]<<8) & (0xFF<<8))|((response[274]<<16) & (0xFF<<16))|((response[275]<<24) & (0xFF<<24)),
                          (response[276] & 0xFF)|((response[277]<<8) & (0xFF<<8))|((response[278]<<16) & (0xFF<<16))|((response[279]<<24) & (0xFF<<24)),
                          (response[280] & 0xFF)|((response[281]<<8) & (0xFF<<8))|((response[282]<<16) & (0xFF<<16))|((response[283]<<24) & (0xFF<<24)),
                          (response[284] & 0xFF)|((response[285]<<8) & (0xFF<<8))|((response[286]<<16) & (0xFF<<16))|((response[287]<<24) & (0xFF<<24)),
                          (response[288] & 0xFF)|((response[289]<<8) & (0xFF<<8))|((response[290]<<16) & (0xFF<<16))|((response[291]<<24) & (0xFF<<24)),
                          (response[292] & 0xFF)|((response[293]<<8) & (0xFF<<8))|((response[294]<<16) & (0xFF<<16))|((response[295]<<24) & (0xFF<<24)),
                          (response[296] & 0xFF)|((response[297]<<8) & (0xFF<<8))|((response[298]<<16) & (0xFF<<16))|((response[299]<<24) & (0xFF<<24)),
                          (response[300] & 0xFF)|((response[301]<<8) & (0xFF<<8))|((response[302]<<16) & (0xFF<<16))|((response[303]<<24) & (0xFF<<24)),
                          (response[304] & 0xFF)|((response[305]<<8) & (0xFF<<8))|((response[306]<<16) & (0xFF<<16))|((response[307]<<24) & (0xFF<<24)),
                          (response[308] & 0xFF)|((response[309]<<8) & (0xFF<<8))|((response[310]<<16) & (0xFF<<16))|((response[311]<<24) & (0xFF<<24)),
                          (response[312] & 0xFF)|((response[313]<<8) & (0xFF<<8))|((response[314]<<16) & (0xFF<<16))|((response[315]<<24) & (0xFF<<24)),
                          (response[316] & 0xFF)|((response[317]<<8) & (0xFF<<8))|((response[318]<<16) & (0xFF<<16))|((response[319]<<24) & (0xFF<<24)),
                          (response[320] & 0xFF)|((response[321]<<8) & (0xFF<<8))|((response[322]<<16) & (0xFF<<16))|((response[323]<<24) & (0xFF<<24)),
                          (response[324] & 0xFF)|((response[325]<<8) & (0xFF<<8))|((response[326]<<16) & (0xFF<<16))|((response[327]<<24) & (0xFF<<24)),
                          (response[328] & 0xFF)|((response[329]<<8) & (0xFF<<8))|((response[330]<<16) & (0xFF<<16))|((response[331]<<24) & (0xFF<<24)),
                          (response[332] & 0xFF)|((response[333]<<8) & (0xFF<<8))|((response[334]<<16) & (0xFF<<16))|((response[335]<<24) & (0xFF<<24)),
                          (response[336] & 0xFF)|((response[337]<<8) & (0xFF<<8))|((response[338]<<16) & (0xFF<<16))|((response[339]<<24) & (0xFF<<24)),
                          (response[340] & 0xFF)|((response[341]<<8) & (0xFF<<8))|((response[342]<<16) & (0xFF<<16))|((response[343]<<24) & (0xFF<<24)),
                          (response[344] & 0xFF)|((response[345]<<8) & (0xFF<<8))|((response[346]<<16) & (0xFF<<16))|((response[347]<<24) & (0xFF<<24)),
                          (response[348] & 0xFF)|((response[349]<<8) & (0xFF<<8))|((response[350]<<16) & (0xFF<<16))|((response[351]<<24) & (0xFF<<24)),
                          (response[352] & 0xFF)|((response[353]<<8) & (0xFF<<8))|((response[354]<<16) & (0xFF<<16))|((response[355]<<24) & (0xFF<<24)),
                          (response[356] & 0xFF)|((response[357]<<8) & (0xFF<<8))|((response[358]<<16) & (0xFF<<16))|((response[359]<<24) & (0xFF<<24)),
                          (response[360] & 0xFF)|((response[361]<<8) & (0xFF<<8))|((response[362]<<16) & (0xFF<<16))|((response[363]<<24) & (0xFF<<24)),
                          (response[364] & 0xFF)|((response[365]<<8) & (0xFF<<8))|((response[366]<<16) & (0xFF<<16))|((response[367]<<24) & (0xFF<<24)),
                          (response[368] & 0xFF)|((response[369]<<8) & (0xFF<<8))|((response[370]<<16) & (0xFF<<16))|((response[371]<<24) & (0xFF<<24)),
                          (response[372] & 0xFF)|((response[373]<<8) & (0xFF<<8))|((response[374]<<16) & (0xFF<<16))|((response[375]<<24) & (0xFF<<24)),
                          (response[376] & 0xFF)|((response[377]<<8) & (0xFF<<8))|((response[378]<<16) & (0xFF<<16))|((response[379]<<24) & (0xFF<<24)),
                          (response[380] & 0xFF)|((response[381]<<8) & (0xFF<<8))|((response[382]<<16) & (0xFF<<16))|((response[383]<<24) & (0xFF<<24)),
                          (response[384] & 0xFF)|((response[385]<<8) & (0xFF<<8))|((response[386]<<16) & (0xFF<<16))|((response[387]<<24) & (0xFF<<24)),
                          (response[388] & 0xFF)|((response[389]<<8) & (0xFF<<8))|((response[390]<<16) & (0xFF<<16))|((response[391]<<24) & (0xFF<<24)),
                          ],
        }

        # rsp['valid_data_elements'] = struct.unpack('B', response[0x4:0x5])[0]
        # rsp['remaining_pages'] = struct.unpack('B', response[0x5:0x6])[0]
        # rsp['remaining_cycles'] = struct.unpack('<H', response[0x6:0x8])[0]
        # rsp['data'] = struct.unpack('<96I', response[0x8:0x188])
        return rsp 

    def GetIngressOverallStatus(self):
        request = b'\x08\x00\x0a\x01\x80\x01\x00\x00'
        # dumpHex('GetIngressOverallStatus:', self.api(request))
        return self.api(request)

    def GetEgressOverallStatus(self):
        request = b'\x08\x00\x09\x01\xec\x00\x00\x00'
        return self.api(request)

    def GetFramerIngressOverallStatus(self, channel):
        request = b'\x0c\x00\x06\x02\x08\x01\x00\x00' + \
                  struct.pack('B', channel) + \
                  b'\x00\x00\00'
        return self.api(request)

    def GetFramerEgressOverallStatus(self, channel):
        request = b'\x0c\x00\x05\x02\x7c\x01\x00\x00' + \
                  struct.pack('B', channel) + \
                  b'\x00\x00\00'
        return self.api(request)

    def write_bit_field(self, address=0, mask=0xFFFFFFFF, value=0):
        # rsp = self.ReadRegister(address)
        # print('rsp', rsp)
        read = self.read_register(address)
        read &= ~mask
        read |= value & mask
        self.WriteRegister(address, read)

    # Maximum Likelihood Phase Estimator
    def enable_ml_api(self, parm0, parm1, parm3):
        self.write_bit_field(0x8b00013c,3 << 0, (parm1<<1)|parm0)
        self.write_bit_field(0x8b000144,0b1111111,parm3)
        self.write_bit_field(0x8b000140,0b1111111,parm3)

    def register_bit_write(self, addrs, bit_end, bit_init, data):
        read = self.read_register(addrs)
        mask = self._b.get_mask(bit_end, bit_init)
        read &= ~mask
        read |= (data << bit_init) & mask
        self.WriteRegister(addrs, read)

    # 4a.Register writes to control cals. Choices of val:
    # 0xf0000;    # pause
    # 0xf001f;    # resume
    # 0xf03e0;    # reset and pause
    # 0xf03ff;    # reset and resume '''
    def cal_force(self, val=0xf0000):
        self.register_bit_write(addrs=2172654236, bit_end=31, bit_init=4, data = 199938048+6)
        self.register_bit_write(addrs=2172654492, bit_end=31, bit_init=4, data = val)
        self.register_bit_write(addrs=2172653940, bit_end=31, bit_init=4, data = 233495534)
    
    # 4b. Enable/Disable amplitude saturation checker
    # 0xF: turn ON ampl tolerance checker
    # 0X0: turn OFF ampl tolerance checker
    def cal_force_chkr(self, val=0x0):
        self.register_bit_write(addrs=2172654236, bit_end=31, bit_init=4, data = 199938048+16)
        self.register_bit_write(addrs=2172654492, bit_end=31, bit_init=4, data = val)  
        self.register_bit_write(addrs=2172653940, bit_end=31, bit_init=4, data = 233495534)

    # Example
    # enable_bps_api( 0, 125)
    # enable_ml_api( 0, 0, 125)
    # set_ffe_api( 0, 4, 4, 7, 0, [1, 3], 204)
    # set_fcr_api( 5, 19, [15, 15])
    # set_itr_api( [1, 80, 2, 1, 2], [1, 32, 64], 1)
    # set_fcr2_api(53)
    # BPS
    def enable_bps_api(self, parm0, parm1):
        '''
        default = 0, 121
        improv0 = 0, 125
        '''
        self.write_bit_field(0x8b000130,1,parm0)
        self.write_bit_field(0x8b000138,0b1111111, parm1)
        self.write_bit_field(0x8b000134,0b1111111, parm1)

    # Cycle Slip Corrector
    def enable_csc_api(self, parm0, parm1, parm2):
        '''
        default = 1, 17, 160
        imprv0 = 0, 8, 40
        '''
        tmp0 = 0
        tmp1 = 0

        if ((parm1% 2) != 0):
            tmp1      = -1
            tmp0 = parm2/ (2 * 4)
        else:
            tmp1      = 0
            tmp0 = 0

        self.write_bit_field(0x8f000048,1<<14,parm0<<14)
        self.write_bit_field(0x8f00002C,1<<14, parm0<<14)
        self.write_bit_field(0x8f000048,0b11111, parm1)
        self.write_bit_field(0x8f000048,0b1111111111 <<21, tmp1<<21)
        self.write_bit_field(0x8f00004c,0b11111,tmp0)
        self.write_bit_field(0x8f00002C,0b11111, parm1)
        self.write_bit_field(0x8f00002C,0b1111111111 <<21, tmp1<<21)
        self.write_bit_field(0x8f000030,0b11111, tmp0)

    # Interpolator Timing Recovery
    def set_itr_api(self, parm0, parm1, parm2):
        '''
        default = [1, 80, 2, 4, 2], [1, 32, 128], 1
        imprv0 =  [1, 80, 2, 1, 2], [1, 32, 128], 1
        '''
        cp = parm0
        tn = parm1
        self.write_bit_field(0x8a00005c,1<<24,cp[0]<<24)
        self.write_bit_field(0x8a000058,0b11111111, cp[1])
        self.write_bit_field(0x8a000058,0b11<<8, cp[2]<<8)
        self.write_bit_field(0x8a00005c,0b111<<25, cp[3]<<25)
        self.write_bit_field(0x8a00005c,0b111<<28, cp[4]<<28)
        self.write_bit_field(0x8a000060,0b11111111<<17,tn[0]<<17)
        self.write_bit_field(0x8a000064,0b11111111, tn[1])
        self.write_bit_field(0x8a000064,0b1111111111<<8, tn[2]<<8)
        self.write_bit_field(0x8a000084,1<<26, parm2<<26)

    # FFE
    def set_ffe_api(self, parm0, parm1, parm2, parm3, parm4, parm5, parm6):
        '''
        default = 0, 3, 3, 5, 1, [1,0], 1.2
        imrpv0  = 0, 4, 4, 7, 0, [1,0], 0.8
        09.11:  = 0, 4, 4, 7, 0, [1,3], 0.8
        '''
        bg, hg, lg = parm1, parm2, parm3
        bg = bg << 9 | bg << 6 | bg << 3 | bg << 0
        hg = hg << 9 | hg << 6 | hg << 3 | hg << 0
        lg = lg << 9 | lg << 6 | lg << 3 | lg << 0
        self.write_bit_field(0x8980008c,0b11111111111111111111, parm0)
        self.write_bit_field(0x89800078,0xFFFFFF, hg<<12|bg)
        self.write_bit_field(0x8980007c,0b111111111111, lg)
        self.write_bit_field(0x89800080,1<<23, parm4<<23)
        self.write_bit_field(0x8980007c,1<<14, parm5[0]<<14)
        self.write_bit_field(0x8980007c,3<<15, parm5[1]<<14)
        self.write_bit_field(0x89800080,0b111111111111, parm6)

    # FCR
    def set_fcr_api(self, parm0, parm1, parm2):
        '''
        default = 1, 20, [13,14] # ref13: 1,19, [13,14]
        imprv0  = 7, 21, [15,15]
        09.11   = 5, 21, [15,15]
        '''
        self.write_bit_field(0x8a8002fc,3<<23, parm0<<23)
        self.write_bit_field(0x8a8002fc,0b11111<<25, parm1<<25)
        self.write_bit_field(0x88800178,0b1111<<26,  parm2[0]<<26)
        self.write_bit_field(0x8880017c,0b1111<<14, parm2[1]<<14)

    # FCR (filter constant)
    def set_fcr2_api(self, parm0):
        '''
        default = 45
        imprv0  = 53
        '''
        self.write_bit_field(0x8a8002fc,0b11111111<<11, parm0<<11)

    # self.getSignInt(rsp['temperature_id_1'], 11, 2)
    def getSignInt(self, n, width, precision):
        n = n & ((1 << width) - 1)
        # if n >= 2 ** (width - 1):
        #     n -= 2 ** width
        # return n / ( 2 ** precision)

        if n >= 1 << (width - 1):
            n -= 1 << width
        return n / ( 1 << precision)

    # Below is the Python code to dump ECID info on the modules in Neo manufacture line, please be noted and once you get the registers dump value please send to us,
    # available in fw <=1.18.1, in fw>1.28.x, replaced by api GetSerialNumberInformation
    def read_ECID(self, row=219):
        from .canopus_api import CanopusApi
        ca = CanopusApi(self)
        ca.UpdateOneRegister(0x96821008, 1 << 23, 1 << 23)
        ca.UpdateOneRegister(0x96821004, 0x1E << 16, 0x7FF << 16)
        ca.UpdateOneRegister(0x96821004, 0x32 << 0, 0x7FF << 0)
        ca.UpdateOneRegister(0x96821000, 1 << 1, 1 << 1)
        ca.UpdateOneRegister(0x96821000, 0 << 17, 7 << 17)
        reg = (ca.ReadRegister(0x96821000)['value'] >> 4) & (0x1FFF)
        reg = ((reg & 0xFF00) | row)
        ca.UpdateOneRegister(0x96821000, reg << 4, 0x1fff << 4)
        ca.UpdateOneRegister(0x96821000, 2 << 17, 7 << 17)
        ca.UpdateOneRegister(0x96821000, 0 << 1, 1 << 1)
        pgm_done = 0
        t_out = 0
        while ((pgm_done == 0) and (t_out < 500)):
            pgm_done = ca.ReadRegister(0x9682100c)['value'] & 1
            t_out += 1
            print("pgm in process, t_out={}".format(t_out))
        assert (t_out < 500)
        value = (ca.ReadRegister(0x96821010)['value'])
        print(value)
        return value

