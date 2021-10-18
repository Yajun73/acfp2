from .broker import Broker
from .flash import Flash

import struct

CFG_TABLE_START_ADDR = 0x300000
CFG_TABLE_LENGTH = 299 #263
CFG_TABLE_VALID_FLAG = 0x304000 - 1

CFG_PARAMETERS = [
    ('hrx_mapping_0', 0, 1, 'B'), 
    ('hrx_mapping_1', 1, 1, 'B'),
    ('hrx_mapping_2', 2, 1, 'B'), 
    ('hrx_mapping_3', 3, 1, 'B'), 
    ('htx_mapping_0', 4, 1, 'B'), 
    ('htx_mapping_1', 5, 1, 'B'),
    ('htx_mapping_2', 6, 1, 'B'), 
    ('htx_mapping_3', 7, 1, 'B'),
    ('path', 8, 1, 'B'),
    ('line_fec', 9, 1, 'B'),
    ('pilot_symbol_separation', 10, 1, 'B'),
    ('line_shaping', 11, 1, 'B'),
    ('line_modulation', 12, 1, 'B'),
    ('bcd_mode', 13, 4, '<I'),  # uint32_t
    ('ltx_osr', 17, 1, 'B'),
    ('lrx_osr', 18, 1, 'B'),
    ('reference_clock', 19, 4, '<I'), # uint32_t
    ('signal_type_0', 23, 1, 'B'),
    ('signal_type_1', 24, 1, 'B'),
    ('signal_type_2', 25, 1, 'B'),
    ('signal_type_3', 26, 1, 'B'),
    ('line_mapping_0', 27, 1, 'B'),
    ('line_mapping_1', 28, 1, 'B'),
    ('line_mapping_2', 29, 1, 'B'),
    ('line_mapping_3', 30, 1, 'B'),
    ('host_modulation', 31, 1, 'B'),
    ('lane0_hi_roll_off_factor', 32, 1, 'B'),
    ('lane0_hi_pulse_shaping_filter', 33, 1, 'B'),
    ('lane1_hq_roll_off_factor', 34, 1, 'B'),
    ('lane1_hq_pulse_shaping_filter', 35, 1, 'B'),
    ('lane2_vi_roll_off_factor', 36, 1, 'B'),
    ('lane2_vi_pulse_shaping_filter', 37, 1, 'B'),
    ('lane3_vq_roll_off_factor', 38, 1, 'B'),
    ('lane3_vq_pulse_shaping_filter', 39, 1, 'B'),
    ('lane0_hi_amplitude', 40, 2, '<H'),
    ('lane1_hq_amplitude', 42, 2, '<H'),
    ('lane2_vi_amplitude', 44, 2, '<H'),
    ('lane3_vq_amplitude', 46, 2, '<H'),
    ('lane0_hi_skew', 48, 2, '<h'), # int16_t
    ('lane1_hq_skew', 50, 2, '<h'),
    ('lane2_vi_skew', 52, 2, '<h'),
    ('lane3_vq_skew', 54, 2, '<h'),
    ('lane0_hi_enable', 56, 1, 'B'),
    ('lane0_hi_coefficients_28', 57, 1, 'b'),
    ('lane0_hi_coefficients_29', 58, 1, 'b'),
    ('lane0_hi_coefficients_30', 59, 1, 'b'),
    ('lane1_hq_enable', 60, 1, 'B'),
    ('lane1_hq_coefficients_28', 61, 1, 'b'),
    ('lane1_hq_coefficients_29', 62, 1, 'b'),
    ('lane1_hq_coefficients_30', 63, 1, 'b'),
    ('lane2_vi_enable', 64, 1, 'B'),
    ('lane2_vi_coefficients_28', 65, 1, 'b'),
    ('lane2_vi_coefficients_29', 66, 1, 'b'),
    ('lane2_vi_coefficients_30', 67, 1, 'b'),
    ('lane3_vq_enable', 68, 1, 'B'),
    ('lane3_vq_coefficients_28', 69, 1, 'b'),
    ('lane3_vq_coefficients_29', 70, 1, 'b'),
    ('lane3_vq_coefficients_30', 71, 1, 'b'),
    ('polarization_h_skew_phase_i', 72, 2, '<h'),
    ('polarization_v_skew_phase_i', 74, 2, '<h'),
    ('host_ingress_lane_polarity', 76, 1, 'B'),
    ('tecTargetTempLsb', 77, 2, '<h'),
    ('vGain1Lsb', 79, 2, '<H'),
    ('vGain2Lsb', 81, 2, '<H'),
    ('vGain3Lsb', 83, 2, '<H'),
    ('vGain4Lsb', 85, 2, '<H'),
    ('vPeak1Lsb', 87, 2, '<H'),
    ('vPeak2Lsb', 89, 2, '<H'),
    ('vPeak3Lsb', 91, 2, '<H'),
    ('vPeak4Lsb', 93, 2, '<H'),
    ('vBxLsb', 95, 2, '<H'),
    ('vByLsb', 97, 2, '<H'),
    ('eqxLsb', 99, 2, '<H'),
    ('eqyLsb', 101, 2, '<H'),
    ('vDrLsb', 103, 2, '<H'),
    ('oaHiLsb', 105, 2, '<H'),
    ('oaHqLsb', 107, 2, '<H'),
    ('oaViLsb', 109, 2, '<H'),
    ('oaVqLsb', 111, 2, '<H'),
    ('txK', 113, 4, '<i'),
    ('txB', 117, 4, '<i'),
    ('rxK', 121, 4, '<i'),
    ('rxB', 125, 4, '<i'),
    ('vccK', 129, 4, '<i'),
    ('vccB', 133, 4, '<i'),
    ('tempK', 137, 4, '<i'),
    ('tempB', 141, 4, '<i'),
    ('tempSrc', 145, 4, '<I'),
    ('lpwrTempK', 149, 4, '<i'),
    ('lpwrTempB', 153, 4, '<i'),
    ('x6Param', 157, 4, '<i'),
    ('x6Pow', 161, 1, 'B'),
    ('x5Param', 162, 4, '<i'),
    ('x5Pow', 166, 1, 'B'),
    ('x4Param', 167, 4, '<i'),
    ('x4Pow', 171, 1, 'B'),
    ('x3Param', 172, 4, '<i'),
    ('x3Pow', 176, 1, 'B'),
    ('x2Param', 177, 4, '<i'),
    ('x2Pow', 181, 1, 'B'),
    ('x1Param', 182, 4, '<i'),
    ('x1Pow', 186, 1, 'B'),
    ('x0Param', 187, 4, '<i'),
    ('x0Pow', 191, 1, 'B'),
    ('piX3Param', 192, 4, '<i'),
    ('piX3Pow', 196, 1, 'B'),
    ('piX2Param', 197, 4, '<i'),
    ('piX2Pow', 201, 1, 'B'),
    ('piX1Param', 202, 4, '<i'),
    ('piX1Pow', 206, 1, 'B'),
    ('piX0Param', 207, 4, '<i'),
    ('piX0Pow', 211, 1, 'B'),
    ('txPowerTargetDefaultVoa', 212, 2, '<h'),
    ('rxLosSrc', 214, 4, '<I'),
    ('rxLosAssert', 218, 4, '<i'),
    ('rxLosDeassert', 222, 4, '<i'),
    ('txPowerTarget', 226, 4, '<i'),
    ('txPowerVoaTarget', 230, 2, 'H'), # no use
    ('vb_x_k', 232, 4, '<i'),
    ('vb_x_b', 236, 4, '<i'),
    ('vb_y_k', 240, 4, '<i'),
    ('vb_y_b', 244, 4, '<i'),
    ('rx_voa', 248, 2, '<H'),
    ('vga', 250, 4, '<I'),
    ('itla_default_power', 254, 4, '<I'),
    ('dsp_vdd', 258, 2, '<H'),
    ('dsp_use_channel_1', 260, 1, 'B'),
    ('dsp_use_channel_2', 261, 1, 'B'),   
    ('dsp_mode', 262, 1, 'B'),   
    ('default_ph_xi_dac', 263, 4, '<i'),
    ('default_ph_xq_dac', 267, 4, '<i'),
    ('default_ph_xp_dac', 271, 4, '<i'),
    ('default_ph_yi_dac', 275, 4, '<i'),
    ('default_ph_yq_dac', 279, 4, '<i'),
    ('default_ph_yp_dac', 283, 4, '<i'),                          
    ('default_peak_detector_0', 287, 2, '<H'),                          
    ('default_peak_detector_1', 289, 2, '<H'),                          
    ('default_peak_detector_2', 291, 2, '<H'),                          
    ('default_peak_detector_3', 293, 2, '<H'), 
    ('txPowerTargetDefaultVoa_K', 295, 4, '<i'),                                                           
]

CFG_TABLE_DATA_FLAG = 0x304000 - 256

class ConfigurationOld:
    def __init__(self, broker):
        self._b = broker

    def load(self):
        f = Flash(self._b)
        flags = f.rb(CFG_TABLE_DATA_FLAG, 256)
        self.download = flags[255]

        self.raw_data = f.rb(CFG_TABLE_START_ADDR, CFG_TABLE_LENGTH)
        self.config = {}
        for entry in CFG_PARAMETERS:
            # print(entry[0])
            self.config[entry[0]] = struct.unpack(entry[3], self.raw_data[entry[1]:entry[1] + entry[2]])[0]

    def save(self):
        self.save_data = bytearray()
        for entry in CFG_PARAMETERS:
            # print(entry[0])
            self.save_data += struct.pack(entry[3], self.config[entry[0]])
        f = Flash(self._b)
        f.erase_sector(CFG_TABLE_START_ADDR // Flash.SECTOR_SIZE)
        f.erase_sector((CFG_TABLE_START_ADDR // Flash.SECTOR_SIZE) + 1)
        f.program(CFG_TABLE_START_ADDR, self.save_data)
        f.program(CFG_TABLE_VALID_FLAG, b'\x5a')


