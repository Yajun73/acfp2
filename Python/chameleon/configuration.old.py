'''
usage:
cfg.loadAll()
cfg.saveAll()
cfg.exportAll('demo.xlsx')
'''
import sys
import os
sys.path.append("..")

from .broker import Broker
from .flash import Flash
from .version import Version
from .canopus import Canopus

from .configurationOld import ConfigurationOld

import struct
from chameleon.crc32 import insertCrc32Ahead
from chameleon.common import extendStreamWithPad

CFG_TABLE_DATA_FLAG_ADDR = 0x304000 - 256
CFG_TABLE_VALID_FLAG = 0x304000 - 1

IS_FLOAT = 1
IS_INT = 0

DSP_CFG_PARAMETERS = [
    ('crc32_other', 0, 4, '<I', IS_INT, 0, '', ''),    
    ('hrx_mapping_0', 4, 1, 'B', IS_INT, 0, 'SetHostBallMap', ''), 
    ('hrx_mapping_1', 5, 1, 'B', IS_INT, 0, '', ''),
    ('hrx_mapping_2', 6, 1, 'B', IS_INT, 0, '', ''), 
    ('hrx_mapping_3', 7, 1, 'B', IS_INT, 0, '', ''), 
    ('htx_mapping_0', 8, 1, 'B', IS_INT, 0, '', ''), 
    ('htx_mapping_1', 9, 1, 'B', IS_INT, 0, '', ''),
    ('htx_mapping_2', 10, 1, 'B', IS_INT, 0, '', ''), 
    ('htx_mapping_3', 11, 1, 'B', IS_INT, 0, '', ''),
    ('path', 12, 1, 'B', IS_INT, 0, 'setTranceiverMode', ''),
    ('line_fec', 13, 1, 'B', IS_INT, 0, '', ''),
    ('pilot_symbol_separation', 14, 1, 'B', IS_INT, 0, '', ''),
    ('line_shaping', 15, 1, 'B', IS_INT, 0, '', ''),
    ('line_modulation', 16, 1, 'B', IS_INT, 0, '', '4:QPSK, 6:QAM8, 8: QAM16'),
    ('bcd_mode', 17, 4, '<I', IS_INT, 0, '', ''),  # uint32_t
    ('ltx_osr', 21, 1, 'B', IS_INT, 0, '', ''),
    ('lrx_osr', 22, 1, 'B', IS_INT, 0, '', ''),
    ('reference_clock', 23, 4, '<I', IS_INT, 0, '', ''), # uint32_t
    ('signal_type_0', 27, 1, 'B', IS_INT, 0, '', ''),
    ('signal_type_1', 28, 1, 'B', IS_INT, 0, '', ''),
    ('signal_type_2', 29, 1, 'B', IS_INT, 0, '', ''),
    ('signal_type_3', 30, 1, 'B', IS_INT, 0, '', ''),
    ('line_mapping_0', 31, 1, 'B', IS_INT, 0, '', ''),
    ('line_mapping_1', 32, 1, 'B', IS_INT, 0, '', ''),
    ('line_mapping_2', 33, 1, 'B', IS_INT, 0, '', ''),
    ('line_mapping_3', 34, 1, 'B', IS_INT, 0, '', ''),
    ('host_modulation', 35, 1, 'B', IS_INT, 0, '', ''),
    ('lane0_hi_roll_off_factor', 36, 1, 'B', IS_INT, 0, 'SetLineEgressHighSrPulseShaping', ''),
    ('lane0_hi_pulse_shaping_filter', 37, 1, 'B', IS_INT, 0, '', ''),
    ('lane1_hq_roll_off_factor', 38, 1, 'B', IS_INT, 0, '', ''),
    ('lane1_hq_pulse_shaping_filter', 39, 1, 'B', IS_INT, 0, '', ''),
    ('lane2_vi_roll_off_factor', 40, 1, 'B', IS_INT, 0, '', ''),
    ('lane2_vi_pulse_shaping_filter', 41, 1, 'B', IS_INT, 0, '', ''),
    ('lane3_vq_roll_off_factor', 42, 1, 'B', IS_INT, 0, '', ''),
    ('lane3_vq_pulse_shaping_filter', 43, 1, 'B', IS_INT, 0, '', ''),
    ('lane0_hi_amplitude', 44, 2, '<H', IS_INT, 0, 'SetLineEgressHighSrLaneAmplitude', ''),
    ('lane1_hq_amplitude', 46, 2, '<H', IS_INT, 0, '', ''),
    ('lane2_vi_amplitude', 48, 2, '<H', IS_INT, 0, '', ''),
    ('lane3_vq_amplitude', 50, 2, '<H', IS_INT, 0, '', ''),
    ('lane0_hi_skew', 52, 2, '<h', IS_INT, 0, 'SetLineEgressHighSrLaneSkew', ''), # int16_t
    ('lane1_hq_skew', 54, 2, '<h', IS_INT, 0, '', ''),
    ('lane2_vi_skew', 56, 2, '<h', IS_INT, 0, '', ''),
    ('lane3_vq_skew', 58, 2, '<h', IS_INT, 0, '', ''),
    ('lane0_hi_enable', 60, 1, 'B', IS_INT, 0, '', ''),
    ('lane0_hi_coefficients_28', 61, 1, 'b', IS_INT, 0, 'SetLineEgressHighSrPreEmphasis', ''),
    ('lane0_hi_coefficients_29', 62, 1, 'b', IS_INT, 0, '', ''),
    ('lane0_hi_coefficients_30', 63, 1, 'b', IS_INT, 0, '', ''),
    ('lane1_hq_enable', 64, 1, 'B', IS_INT, 0, '', ''),
    ('lane1_hq_coefficients_28', 65, 1, 'b', IS_INT, 0, '', ''),
    ('lane1_hq_coefficients_29', 66, 1, 'b', IS_INT, 0, '', ''),
    ('lane1_hq_coefficients_30', 67, 1, 'b', IS_INT, 0, '', ''),
    ('lane2_vi_enable', 68, 1, 'B', IS_INT, 0, '', ''),
    ('lane2_vi_coefficients_28', 69, 1, 'b', IS_INT, 0, '', ''),
    ('lane2_vi_coefficients_29', 70, 1, 'b', IS_INT, 0, '', ''),
    ('lane2_vi_coefficients_30', 71, 1, 'b', IS_INT, 0, '', ''),
    ('lane3_vq_enable', 72, 1, 'B', IS_INT, 0, '', ''),
    ('lane3_vq_coefficients_28', 73, 1, 'b', IS_INT, 0, '', ''),
    ('lane3_vq_coefficients_29', 74, 1, 'b', IS_INT, 0, '', ''),
    ('lane3_vq_coefficients_30', 75, 1, 'b', IS_INT, 0, '', ''),
    ('polarization_h_skew_phase_i', 76, 2, '<h', IS_INT, 0, 'SetLineIngressSkew', ''),
    ('polarization_v_skew_phase_i', 78, 2, '<h', IS_INT, 0, '', ''),
    ('host_ingress_lane_polarity', 80, 1, 'B', IS_INT, 0, 'SetHostIngressLanePolarity', ''),    
    ('deleted_coefficients_0', 81, 2, '<h', IS_INT, 0, '', ''),
    ('deleted_coefficients_1', 83, 2, '<h', IS_INT, 0, '', ''),
    ('deleted_coefficients_2', 85, 2, '<h', IS_INT, 0, '', ''),
    ('deleted_low_eye', 87, 2, '<h', IS_INT, 0, '', ''),
    ('deleted_high_eye', 89, 2, '<h', IS_INT, 0, '', ''),    
    ('tecTargetTempLsb', 91, 2, '<h', IS_FLOAT, 2, 'CDM & Driver', ''),
    ('vGain1Lsb', 93, 2, '<H', IS_INT, 0, '', ''),
    ('vGain2Lsb', 95, 2, '<H', IS_INT, 0, '', ''),
    ('vGain3Lsb', 97, 2, '<H', IS_INT, 0, '', ''),
    ('vGain4Lsb', 99, 2, '<H', IS_INT, 0, '', ''),
    ('vPeak1Lsb', 101, 2, '<H', IS_INT, 0, '', ''),
    ('vPeak2Lsb', 103, 2, '<H', IS_INT, 0, '', ''),
    ('vPeak3Lsb', 105, 2, '<H', IS_INT, 0, '', ''),
    ('vPeak4Lsb', 107, 2, '<H', IS_INT, 0, '', ''),
    ('vBxLsb', 109, 2, '<H', IS_FLOAT, 2, '', ''),
    ('vByLsb', 111, 2, '<H', IS_FLOAT, 2, '', ''),
    ('eqxLsb', 113, 2, '<H', IS_FLOAT, 2, '', ''),
    ('eqyLsb', 115, 2, '<H', IS_FLOAT, 2, '', ''),
    ('vDrLsb', 117, 2, '<H', IS_FLOAT, 2, '', ''),
    ('oaHiLsb', 119, 2, '<H', IS_FLOAT, 2, 'ICR', ''),
    ('oaHqLsb', 121, 2, '<H', IS_FLOAT, 2, '', ''),
    ('oaViLsb', 123, 2, '<H', IS_FLOAT, 2, '', ''),
    ('oaVqLsb', 125, 2, '<H', IS_FLOAT, 2, '', ''),
    ('txPowerTargetDefaultVoa', 127, 2, '<h', IS_FLOAT, 3, '', ''),
    ('txPowerTarget', 129, 4, '<i', IS_FLOAT, 4, '', ''),
    ('txPowerVoaTarget', 133, 2, 'H', IS_INT, 0, '', ''), # no use
    ('vb_x_k', 135, 4, '<i', IS_FLOAT, 6, '', ''),
    ('vb_x_b', 139, 4, '<i', IS_FLOAT, 4, '', ''),
    ('vb_y_k', 143, 4, '<i', IS_FLOAT, 6, '', ''),
    ('vb_y_b', 147, 4, '<i', IS_FLOAT, 4, '', ''),
    ('rx_voa', 151, 2, '<H', IS_FLOAT, 2, '', ''),
    ('vga', 153, 4, '<I', IS_FLOAT, 2, '', ''),
    ('itla_default_power', 157, 4, '<I', IS_FLOAT, 2, '', ''),
    ('dsp_vdd', 161, 2, '<H', IS_INT, 0, '', ''),
    ('dsp_use_channel_1', 163, 1, 'B', IS_INT, 0, '', ''),
    ('dsp_use_channel_2', 164, 1, 'B', IS_INT, 0, '', ''),      
    ('default_ph_xi_dac', 165, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_ph_xq_dac', 169, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_ph_xp_dac', 173, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_ph_yi_dac', 177, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_ph_yq_dac', 181, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_ph_yp_dac', 185, 4, '<i', IS_FLOAT, 4, '', ''),
    ('default_peak_detector_0', 189, 2, '<H', IS_INT, 0, '', ''),                          
    ('default_peak_detector_1', 191, 2, '<H', IS_INT, 0, '', ''),                          
    ('default_peak_detector_2', 193, 2, '<H', IS_INT, 0, '', ''),                          
    ('default_peak_detector_3', 195, 2, '<H', IS_INT, 0, '', ''),                              
    ('txPowerTargetDefaultVoa_K', 197, 4, '<i', IS_FLOAT, 4, '', ''),                              
    ('avs_ratio', 201, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_agc_sig_ref_hi', 202, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_agc_sig_ref_hq', 203, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_agc_sig_ref_vi', 204, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_agc_sig_ref_vq', 205, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_los_sig_thres_hi', 206, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_los_sig_thres_hq', 207, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_los_sig_thres_vi', 208, 1, 'B', IS_INT, 0, '', ''),   
    ('lrx_los_sig_thres_vq', 209, 1, 'B', IS_INT, 0, '', ''),   
]

COMMON_PARAMETERS = [
    ('crc32_common', 0, 4, '<I', IS_INT, 0, '', ''),        
    ('cfg_version', 4, 4, '<I', IS_INT, 0, '', ''),    
    ('txK', 8, 4, '<i', IS_FLOAT, 7, '', ''),
    ('txB', 12, 4, '<i', IS_FLOAT, 7, '', ''),
    ('rxK', 16, 4, '<i', IS_FLOAT, 7, '', ''),
    ('rxB', 20, 4, '<i', IS_FLOAT, 4, '', ''),
    ('vccK', 24, 4, '<i', IS_FLOAT, 7, '', ''),
    ('vccB', 28, 4, '<i', IS_FLOAT, 5, '', ''),
    ('tempK', 32, 4, '<i', IS_FLOAT, 4, '', ''),
    ('tempB', 36, 4, '<i', IS_FLOAT, 4, '', ''),
    ('tempSrc', 40, 4, '<I', IS_INT, 0, '', ''),
    ('lpwrTempK', 44, 4, '<i', IS_FLOAT, 4, '', ''),
    ('lpwrTempB', 48, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x6Param', 52, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x6Pow', 56, 1, 'B', IS_INT, 0, '', ''),
    ('x5Param', 57, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x5Pow', 61, 1, 'B', IS_INT, 0, '', ''),
    ('x4Param', 62, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x4Pow', 66, 1, 'B', IS_INT, 0, '', ''),
    ('x3Param', 67, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x3Pow', 71, 1, 'B', IS_INT, 0, '', ''),
    ('x2Param', 72, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x2Pow', 76, 1, 'B', IS_INT, 0, '', ''),
    ('x1Param', 77, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x1Pow', 81, 1, 'B', IS_INT, 0, '', ''),
    ('x0Param', 82, 4, '<i', IS_FLOAT, 4, '', ''),
    ('x0Pow', 86, 1, 'B', IS_INT, 0, '', ''),
    ('piX3Param', 87, 4, '<i', IS_FLOAT, 4, '', ''),
    ('piX3Pow', 91, 1, 'B', IS_INT, 0, '', ''),
    ('piX2Param', 92, 4, '<i', IS_FLOAT, 4, '', ''),
    ('piX2Pow', 96, 1, 'B', IS_INT, 0, '', ''),
    ('piX1Param', 97, 4, '<i', IS_FLOAT, 4, '', ''),
    ('piX1Pow', 101, 1, 'B', IS_INT, 0, '', ''),
    ('piX0Param', 102, 4, '<i', IS_FLOAT, 4, '', ''),
    ('piX0Pow', 106, 1, 'B', IS_INT, 0, '', ''),
    ('dsp_mode', 107, 1, 'B', IS_INT, 0, '', '0:200G_QPSK, 1:400ZR, 2:200G-16QAM_PS, 3:100G_QPSK, 4:400G_16QAM, 5:200G_16QAM'),        
    ('rxLosSrc', 108, 1, 'B', IS_INT, 0, '', ''),
    ('rxLosAssert', 109, 4, '<i', IS_FLOAT, 4, '', ''),
    ('rxLosDeassert', 113, 4, '<i', IS_FLOAT, 4, '', ''), 
    ('htx_lane0_coefs_0', 117, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane0_coefs_1', 119, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane0_coefs_2', 121, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane0_low_eye', 123, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane0_high_eye', 125, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane1_coefs_0', 127, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane1_coefs_1', 129, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane1_coefs_2', 131, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane1_low_eye', 133, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane1_high_eye', 135, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane2_coefs_0', 137, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane2_coefs_1', 139, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane2_coefs_2', 141, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane2_low_eye', 143, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane2_high_eye', 145, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane3_coefs_0', 147, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane3_coefs_1', 149, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane3_coefs_2', 151, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane3_low_eye', 153, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane3_high_eye', 155, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane4_coefs_0', 157, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane4_coefs_1', 159, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane4_coefs_2', 161, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane4_low_eye', 163, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane4_high_eye', 165, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane5_coefs_0', 167, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane5_coefs_1', 169, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane5_coefs_2', 171, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane5_low_eye', 173, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane5_high_eye', 175, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane6_coefs_0', 177, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane6_coefs_1', 179, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane6_coefs_2', 181, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane6_low_eye', 183, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane6_high_eye', 185, 2, '<h', IS_INT, 0, '', ''),
    ('htx_lane7_coefs_0', 187, 2, '<h', IS_INT, 0, '', ''),    
    ('htx_lane7_coefs_1', 189, 2, '<h', IS_INT, 0, '', ''),  
    ('htx_lane7_coefs_2', 191, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane7_low_eye', 193, 2, '<h', IS_INT, 0, '', ''), 
    ('htx_lane7_high_eye', 195, 2, '<h', IS_INT, 0, '', ''),                       
]

class Configuration:
    def __init__(self, broker):
        self._b = broker
        self.flash = Flash(self._b)
        self.config = {}  
        if not self.checkParameters(COMMON_PARAMETERS):
            print("COMMON_PARAMETERS has error, please check!")
            sys.exit(1)
        if not self.checkParameters(DSP_CFG_PARAMETERS):
            print("DSP_CFG_PARAMETERS has error, please check!")
            sys.exit(1)

    def checkParameters(self, rows):
        prev_row_offset = 0
        prev_row_bytes = 0
        for i in range(len(rows)):
            if (prev_row_offset + prev_row_bytes != rows[i][1]):
                return False
            prev_row_offset = rows[i][1]
            prev_row_bytes = rows[i][2]
        return True
    
    def getParametersLength(self, rows):
        bytes = 0
        for row in rows:
            bytes += row[2]            
        return bytes
        
    def load(self):
        f = self.flash
        flags = f.rb(CFG_TABLE_DATA_FLAG_ADDR, 256)
        self.download = flags[255]
        self.config = {}  
        self.loadCommon()   
        found = False    
        for row in Flash.availModes:
            if self.config['Common']['dsp_mode'] == row[2]:
                found = True
                break
        if not found:
            print('invalid dsp_mode')
            return False        
        self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)
        return True

    def loadAll(self):
        f = self.flash
        flags = f.rb(CFG_TABLE_DATA_FLAG_ADDR, 256)
        self.download = flags[255]
        self.config = {}  
        self.loadCommon()   
        # self.loadOne('200G-QPSK', f.CFG_START_ADDR_200G_QPSK, DSP_CFG_PARAMETERS)
        for row in Flash.availModes:
            self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)

    def loadCommon(self):
        self.loadOne('Common', Flash.CFG_START_ADDR_COMMON, COMMON_PARAMETERS)

    def saveCommon(self):
        self.saveOne('Common', Flash.CFG_START_ADDR_COMMON, COMMON_PARAMETERS)

    # def loadOther(self):
    #     if self.config['Common']['dsp_mode'] == Canopus.DSP_MODE_16QAM_PS:    
    #         self.loadOne('16QAM-PS', Flash.CFG_START_ADDR_16QAM_PS, DSP_CFG_PARAMETERS) # 200G-16QAM-PS
    #     else:
    #         self.loadOne('200G-QPSK', Flash.CFG_START_ADDR_200G_QPSK, DSP_CFG_PARAMETERS)

    def save(self):
        f = self.flash
        self.saveCommon()
        found = False   
        for row in Flash.availModes:
            if self.config['Common']['dsp_mode'] == row[2]:
                found = True
                break
        if not found:
            print('invalid dsp_mode')
            return False
        self.saveOne(row[0], row[1], DSP_CFG_PARAMETERS)
        f.program(CFG_TABLE_VALID_FLAG, b'\x5a')
        return True
    
    def loadDefault200G_16QAM(self):
        self.config['200G-16QAM'] = self.config['16QAM-PS'].copy() # 200G-16QAM-PS
        self.config['200G-16QAM']['line_fec'] = 0
        self.config['200G-16QAM']['line_shaping'] = 0

    def loadDefaultZR(self):
        self.config['400ZR'] = self.config['16QAM-PS'].copy() # 200G-16QAM-PS
        self.config['400ZR']['line_fec'] = 4
        self.config['400ZR']['pilot_symbol_separation'] = 0
        self.config['400ZR']['line_shaping'] = 0
        self.config['400ZR']['line_modulation'] = 8
        self.config['400ZR']['bcd_mode'] = 2400
        self.config['400ZR']['ltx_osr'] = 0
        self.config['400ZR']['lrx_osr'] = 2
        self.config['400ZR']['signal_type_0'] = 4
        self.config['400ZR']['signal_type_1'] = 4
        self.config['400ZR']['signal_type_2'] = 4
        self.config['400ZR']['signal_type_3'] = 4
        self.config['400ZR']['line_mapping_0'] = 0
        self.config['400ZR']['line_mapping_1'] = 0
        self.config['400ZR']['line_mapping_2'] = 0
        self.config['400ZR']['line_mapping_3'] = 0
        self.config['400ZR']['lane0_hi_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane1_hq_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane2_vi_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane3_vq_amplitude'] = int(0.6*65536)
        self.config['400ZR']['lane0_hi_skew'] = int(0 * 512)
        self.config['400ZR']['lane1_hq_skew'] = int(-0.11 * 512)
        self.config['400ZR']['lane2_vi_skew'] = int(-0.37 * 512)
        self.config['400ZR']['lane3_vq_skew'] = int(-0.54 * 512)
        self.config['400ZR']['polarization_h_skew_phase_i'] = -4
        self.config['400ZR']['polarization_v_skew_phase_i'] = 9
        self.config['400ZR']['lane0_hi_coefficients_28'] = -12
        self.config['400ZR']['lane0_hi_coefficients_29'] = 89
        self.config['400ZR']['lane0_hi_coefficients_30'] = -12
        self.config['400ZR']['lane1_hq_coefficients_28'] = -12
        self.config['400ZR']['lane1_hq_coefficients_29'] = 89
        self.config['400ZR']['lane1_hq_coefficients_30'] = -12
        self.config['400ZR']['lane2_vi_coefficients_28'] = -12
        self.config['400ZR']['lane2_vi_coefficients_29'] = 89
        self.config['400ZR']['lane2_vi_coefficients_30'] = -12
        self.config['400ZR']['lane3_vq_coefficients_28'] = -12
        self.config['400ZR']['lane3_vq_coefficients_29'] = 89
        self.config['400ZR']['lane3_vq_coefficients_30'] = -12
        self.config['400ZR']['avs_ratio'] = 15

    def saveAll(self):
        f = self.flash
        self.saveCommon()   
        for row in Flash.availModes:
            self.saveOne(row[0], row[1], DSP_CFG_PARAMETERS)             
        f.program(CFG_TABLE_VALID_FLAG, b'\x5a')

    def loadOne(self, title, startAddr, entries):
        self.config[title] = {}
        f = self.flash
        entryBytesCount = self.getParametersLength(entries)
        self.raw_data = f.rb(startAddr, entryBytesCount)
        self.config[title] = {}
        for entry in entries:
            # self.config[title][entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0]
            multiply = pow(10, entry[5]) 
            if entry[5] == IS_INT:         
                self.config[title][entry[0]] = int(struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0] / multiply)
            else:
                self.config[title][entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0] / multiply

    def saveOne(self, title, startAddr, entries):
        f = self.flash
        self.save_data = bytearray()
        for entry in entries[1:]:
            # self.save_data += struct.pack(entry[3], self.config[title][entry[0]])   
            multiply = pow(10, entry[5])               
            print(entry[0], self.config[title][entry[0]], multiply)    

            self.save_data += struct.pack(entry[3], int(self.config[title][entry[0]] * multiply))        
        self.save_data = insertCrc32Ahead(self.save_data) 
        # f.erase_sector_4k(startAddr)
        # f.program(startAddr, self.save_data)
        datax256 = extendStreamWithPad(self.save_data, 256, b'\xff') 
        f.writeConfigSheetToFlash(startAddr, datax256)

    def loadOneByTitle(self, title):  # loadOneByTitle('16QAM-PS')
        found = False   
        for row in Flash.availModes:
            if row[0] == title:
                found = True
                break
        if not found:
            print('invalid title')
            return False
        self.loadOne(row[0], row[1], DSP_CFG_PARAMETERS)

    def exportOne(self, wb, title, entries):
        ws = wb.create_sheet(title)
        ws.column_dimensions['A'].width = 25   # pre comment     
        ws.column_dimensions['B'].width = 30   # name     
        ws.column_dimensions['C'].width = 15   # bytes     
        ws.column_dimensions['D'].width = 20   # raw value     
        ws.column_dimensions['E'].width = 20   # value after multiply     
        ws.column_dimensions['F'].width = 40   # post comment     
        i = 1
        for entry in entries[1:]: # skip crc
            multiply = pow(10, entry[5]) # multiply factor               
            ws.cell(i, 1, entry[6]) # pre comment
            ws.cell(i, 2, entry[0]) # name
            ws.cell(i, 3, entry[2]) # bytes            
            ws.cell(i, 4, self.config[title][entry[0]]) # raw value
            ws.cell(i, 5, "=ROUND(D{}*{}, 0)".format(i, multiply)) # fomula, value after multiply
            ws.cell(i, 6, entry[7]) # post comment
            i += 1
    
    def exportAll(self, filename='export-config.xlsx'):
        self.loadAll()
        from openpyxl import load_workbook 
        from openpyxl import Workbook
        wb = Workbook()        
        self.exportOne(wb, 'Common', COMMON_PARAMETERS)
        for row in Flash.availModes:
            self.exportOne(wb, row[0], DSP_CFG_PARAMETERS)        
        wb.save(filename)

        print('exportAll', os.path.abspath(filename))
        # because openpyxl does not evalute the formula, so just use MS EXCEL to calculate the formula(open and save) 
        # https://groups.google.com/forum/#!topic/openpyxl-users/TWbBZjLj8Q0
        import win32com.client
        xlApp = win32com.client.Dispatch('Excel.Application')
        # xlBook = xlApp.Workbooks.Open(r'C:\hbhe\project\zte\Python\xxx.xlsx', ReadOnly = False)
        xlBook = xlApp.Workbooks.Open(os.path.abspath(filename), ReadOnly = False)
        xlBook.Save()
        xlApp.quit()