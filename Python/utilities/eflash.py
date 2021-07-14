from enum import Enum
import struct
import time
from .broker import Broker
from .config import Config
from fnmatch import fnmatch

class Eflash:

    DSP_PARAMETERS_HIFC_COEF = [
        ('lane_enable', '<8I', 8*4),
        ('lane_coefficients', '<8*3I', 8*12),
        ('lane_low_eye', '<8I', 8*4),
        ('lane_high_eye', '<8I', 8*4),
    ]

    NEW_CFG_TBL_EN_FLAG = 0
    HW_INFO = 1
    EEP_TBL_LOW = 2
    EEP_TBL_0H = 3
    EEP_TBL_1H = 4
    EEP_TBL_2H = 5
    EEP_TBL_4H = 6
    EEP_TBL_10H = 7
    EEP_TBL_11H = 8
    EEP_TBL_12H = 9
    EEP_TBL_13H = 10
    EEP_TBL_14H = 11
    CFG_TBL_VER = 12
    IQX_TBL = 13
    IQY_TBL = 14
    CALI_TBL_TX_VOA_OFF_VALUE = 15
    CALI_TBL_TX_VOA_LIMIT = 16
    CALI_TBL_RX_VOA_LIMIT = 17
    CALI_TBL_RX_INPUT_OMA_METHOD = 18
    CALI_TBL_RX_INPUT_OMA_WTD_K2 = 19
    CALI_TBL_RX_INPUT_OMA_WTD_K1 = 20
    CALI_TBL_RX_INPUT_OMA_WTD_K0 = 21
    CALI_TBL_RX_INPUT_OMA_RESP_FACTOR = 22
    CALI_TBL_RX_INPUT_OMA_TEMPERATURE_POINT = 23
    CALI_TBL_RX_INPUT_OMA_WAVELENGTH_POINT = 24
    CALI_TBL_RX_INPUT_TOTAL_METHOD = 25
    CALI_TBL_RX_INPUT_TOTAL_WTD_K2 = 26
    CALI_TBL_RX_INPUT_TOTAL_WTD_K1 = 27
    CALI_TBL_RX_INPUT_TOTAL_WTD_K0 = 28
    CALI_TBL_RX_INPUT_TOTAL_RESP_FACTOR = 29
    CALI_TBL_RX_INPUT_TOTAL_TEMPERATURE_POINT = 30
    CALI_TBL_RX_INPUT_TOTAL_FREQ_POINT = 31
    CALI_TBL_RX_INPUT_TOTAL_WAVELENGTH_POINT = 32
    CALI_TBL_TX_OUTPUT_POWER_K = 33
    CALI_TBL_TX_OUTPUT_POWER_B = 34
    CALI_TBL_RX_INPUT_OMA_COEFF6 = 35
    CALI_TBL_RX_INPUT_OMA_COEFF5 = 36
    CALI_TBL_RX_INPUT_OMA_COEFF4 = 37
    CALI_TBL_RX_INPUT_OMA_COEFF3 = 38
    CALI_TBL_RX_INPUT_OMA_COEFF2 = 39
    CALI_TBL_RX_INPUT_OMA_COEFF1 = 40
    CALI_TBL_RX_INPUT_OMA_COEFF0 = 41
    CALI_TBL_SOIP_LV_LIMIT = 42
    CALI_TBL_SOIP_HV_LIMIT = 43
    CALI_TBL_SOIP_LV_LIMIT_HYST = 44
    CALI_TBL_SOIP_HV_LIMIT_HYST = 45
    CALI_TBL_RX_LOS_ASSERT_THRESHOLD = 46
    CALI_TBL_RX_LOS_DEASSERT_THRESHOLD = 47
    CALI_TBL_RX_LOS_ASSERT_THRESHOLD_DBM = 48
    CALI_TBL_RX_LOS_DEASSERT_THRESHOLD_DBM = 49
    CALI_TBL_RXLOSMODESELECT = 50
    CALI_TBL_RXLOS_TH_ADC = 51
    CALI_TBL_RXDELOS_TH_ADC = 52
    CALI_TBL_VCC_K = 53
    CALI_TBL_VCC_B = 54
    CALI_TBL_MOD_TEMP_K = 55
    CALI_TBL_MOD_TEMP_B = 56
    CALI_TBL_LASER_TEMP_K = 57
    CALI_TBL_LASER_TEMP_B = 58
    CALI_TBL_DSP_TEMP_K = 59
    CALI_TBL_DSP_TEMP_B = 60
    CALI_TBL_FREQ = 61
    CALI_TBL_RX_INPUT_TOTAL_K = 62
    CALI_TBL_RX_INPUT_TOTAL_B = 63
    CALI_TBL_TX_OUTPUT_POWER_K_FREQ = 64
    CALI_TBL_RX_INPUT_TOTAL_K_FREQ = 65
    CALI_TBL_TX_OUTPUT_POWER_K_TD = 66
    CALI_TBL_RX_INPUT_TOTAL_K_TD = 67
    CALI_TBL_RX_TIA_VGC_K_TD1 = 68
    CALI_TBL_RX_TIA_VGC_K_TD2 = 69
    CALI_TBL_RX_TIA_VGC_K_WD1 = 70
    CALI_TBL_RX_TIA_VGC_K_WD2 = 71
    CALI_TBL_VOA_CAL_EN = 72
    CALI_TBL_VOAX_COE3_TEMP_K = 73
    CALI_TBL_VOAX_COE3_TEMP_B = 74
    CALI_TBL_VOAX_COE2_TEMP_K = 75
    CALI_TBL_VOAX_COE2_TEMP_B = 76
    CALI_TBL_VOAX_COE1_TEMP_K = 77
    CALI_TBL_VOAX_COE1_TEMP_B = 78
    CALI_TBL_VOAX_COE0_TEMP_K = 79
    CALI_TBL_VOAX_COE0_TEMP_B = 80
    CALI_TBL_VOAY_COE3_TEMP_K = 81
    CALI_TBL_VOAY_COE3_TEMP_B = 82
    CALI_TBL_VOAY_COE2_TEMP_K = 83
    CALI_TBL_VOAY_COE2_TEMP_B = 84
    CALI_TBL_VOAY_COE1_TEMP_K = 85
    CALI_TBL_VOAY_COE1_TEMP_B = 86
    CALI_TBL_VOAY_COE0_TEMP_K = 87
    CALI_TBL_VOAY_COE0_TEMP_B = 88
    CALI_TBL_VOAX_COE = 89
    CALI_TBL_VOAX_TD_K = 90
    CALI_TBL_VOAX_WD_K = 91
    CALI_TBL_VOAY_COE = 92
    CALI_TBL_VOAY_TD_K = 93
    CALI_TBL_VOAY_WD_K = 94
    CALI_TBL_VOA_DB_HYST = 95
    CALI_TBL_VOA_TEMP_HYST = 96
    CALI_TBL_DRIVER_GAIN_CONTROL_EN = 97
    CALI_TBL_DRIVER_GAIN_B = 98
    CALI_TBL_DRIVER_GAIN_K_VCC = 99
    CALI_TBL_DRIVER_GAIN_K_TD1 = 100
    CALI_TBL_DRIVER_GAIN_K_TD2 = 101
    CALI_TBL_DRIVER_GAIN_K_WD = 102
    CALI_TBL_DRIVER_GAIN_H_LIMIT = 103
    CALI_TBL_DRIVER_GAIN_L_LIMIT = 104
    CALI_TBL_HTP_EN = 105
    CALI_TBL_LASER_CASE_TEMP_H_LIMIT = 106
    CALI_TBL_CASE_TEMP_H_LIMIT = 107
    CALI_TBL_PCBA_TEMP_H_LIMIT = 108
    CALI_TBL_DSP_TEMP_H_LIMIT = 109
    CALI_TBL_DSP_LRX_TEMP_H_LIMIT = 110
    CALI_TBL_RX_VOA_CTRL_EN = 111
    CALI_TBL_RX_VOA_CTRL_INTERVAL = 112
    CALI_TBL_RX_VOA_ATT_MAX = 113
    CALI_TBL_RX_VOA_ATT_STEP = 114
    CALI_TBL_RX_VOA_SIGNAL_PWR_H_LEVEL = 115
    CALI_TBL_RX_VOA_SIGNAL_PWR_H_LEVEL_HYST = 116
    CALI_TBL_RX_VOA_VOAX_COE = 117
    CALI_TBL_RX_VOA_VOAX_TD_K = 118
    CALI_TBL_RX_VOA_VOAX_WD_K = 119
    CALI_TBL_RX_VOA_VOAY_COE = 120
    CALI_TBL_RX_VOA_VOAY_TD_K = 121
    CALI_TBL_RX_VOA_VOAY_WD_K = 122
    CALI_TBL_RX_VOA_DB_HYST = 123
    CALI_TBL_RX_VOA_TEMP_HYST = 124
    CTRL_TBL_AVS_EN = 125
    CTRL_TBL_AVS_RATIO = 126
    CTRL_TBL_TOIM_EN = 127
    CTRL_TBL_TOIM_SETTING = 128
    CTRL_TBL_HYBRID_ANGLE_SET_EN = 129
    CTRL_TBL_VT_LOOP_CTRL_EN = 130
    CTRL_TBL_ABC_TARGET_COMPENSATION_EN = 131
    CTRL_TBL_ABC_TARGET_MATRIX = 132
    CTRL_TBL_ABC_TARGET_CAL_METHOD = 133
    CTRL_TBL_DSP_ADC_BW_OPTION1_EN = 134
    CTRL_TBL_DSP2_ADC_BW_OPTION1_EN = 135
    CTRL_TBL_APP_MODE = 136
    BIAS_TBL_WTD_BIAS_EN = 137
    BIAS_TBL_WD_BIAS = 138
    BIAS_TBL_TD_BIAS = 139
    ABC_TBL_THETA_EN = 140
    ABC_TBL_THETA = 141
    ABC_TBL_METHOD_EN = 142
    ABC_TBL_METHOD = 143
    ABC_TBL_POLARITY_EN = 144
    ABC_TBL_POLARITY = 145
    ABC_TBL_ITERATION_EN = 146
    ABC_TBL_ITERATION = 147
    ABC_TBL_PID_EN = 148
    ABC_TBL_PID = 149
    ABC_TBL_IIR_TABLE_EN = 150
    ABC_TBL_IIR_EN = 151
    ABC_TBL_IIR_NUMERATORS = 152
    ABC_TBL_IIR_DENOMINATORS = 153
    ABC_TBL_DITHER_AMP_EN = 154
    ABC_TBL_DITHER_AMP = 155
    ABC_TBL_CONTROL_INTERVAL_EN = 156
    ABC_TBL_CONTROL_INTERVAL = 157
    OSNR_TBL_OSNR_EN = 158
    OSNR_TBL_POWER_DEMARCATION = 159
    OSNR_TBL_KP1 = 160
    OSNR_TBL_KP2 = 161
    OSNR_TBL_TEMP_DEMARCATION = 162
    OSNR_TBL_KT1 = 163
    OSNR_TBL_KT2 = 164
    OSNR_TBL_FREQ_DEMARCATION = 165
    OSNR_TBL_KF1 = 166
    OSNR_TBL_KF2 = 167
    OSNR_TBL_MSE_AVG_TIMES = 168
    OSNR_TBL_MSE_STEPS = 169
    OSNR_TBL_OSNR_STEPS = 170
    OSNR_TBL_OSNR_KM = 171
    OSNR_TBL_OSNR_BM = 172
    DSP_TBL_OTHER_CONTROL = 173
    DSP_TBL_ABC_TARGET_FACTOR = 174
    DSP_TBL_HRX_MAPPING = 175
    DSP_TBL_HTX_MAPPING = 176
    DSP_TBL_PATH = 177
    DSP_TBL_LINE_FEC = 178
    DSP_TBL_PILOT_SYMBOL_SEPARATION = 179
    DSP_TBL_LINE_SHAPING = 180
    DSP_TBL_LINE_MODULATION = 181
    DSP_TBL_BCD_MODE = 182
    DSP_TBL_LTX_OSR = 183
    DSP_TBL_LRX_OSR = 184
    DSP_TBL_REFERENCE_CLOCK = 185
    DSP_TBL_SIGNAL_TYPE = 186
    DSP_TBL_LINE_MAPPING = 187
    DSP_TBL_HOST_MODULATION = 188
    DSP_TBL_HI_ENABLE = 189
    DSP_TBL_HI_COEFFICIENTS = 190
    DSP_TBL_HQ_ENABLE = 191
    DSP_TBL_HQ_COEFFICIENTS = 192
    DSP_TBL_VI_ENABLE = 193
    DSP_TBL_VI_COEFFICIENTS = 194
    DSP_TBL_VQ_ENABLE = 195
    DSP_TBL_VQ_COEFFICIENTS = 196
    DSP_TBL_HI_ATTENUATION = 197
    DSP_TBL_HQ_ATTENUATION = 198
    DSP_TBL_VI_ATTENUATION = 199
    DSP_TBL_VQ_ATTENUATION = 200
    DSP_TBL_HI_SKEW = 201
    DSP_TBL_HQ_SKEW = 202
    DSP_TBL_VI_SKEW = 203
    DSP_TBL_VQ_SKEW = 204
    DSP_TBL_RX_H_SKEW = 205
    DSP_TBL_RX_V_SKEW = 206
    DSP_TBL_HOST_INGRESS_LANE_POLARITY = 207
    DSP_TBL_HOST_EGRESS_LANE_POLARITY = 208
    DSP_TBL_LANE_HIFC_ENABLE = 209
    DSP_TBL_LANE_HIFC_COEF = 210
    DSP_TBL_LANE_HIFC_LOW_EYE = 211
    DSP_TBL_LANE_HIFC_HIGH_EYE = 212
    COSA_TBL_VT = 213
    COSA_TBL_VGC_XI = 214
    COSA_TBL_VGC_XQ = 215
    COSA_TBL_VGC_YI = 216
    COSA_TBL_VGC_YQ = 217
    COSA_TBL_PI_TAR_XI = 218
    COSA_TBL_PI_TAR_XQ = 219
    COSA_TBL_PI_TAR_YI = 220
    COSA_TBL_PI_TAR_YQ = 221
    COSA_TBL_TX_VOA_X = 222
    COSA_TBL_TX_VOA_Y = 223
    COSA_TBL_TX_PN_BIAS = 224
    COSA_TBL_COSA_VOFE = 225
    COSA_TBL_OA_XI = 226
    COSA_TBL_OA_XQ = 227
    COSA_TBL_OA_YI = 228
    COSA_TBL_OA_YQ = 229
    COSA_TBL_RX_VOA_X = 230
    COSA_TBL_RX_VOA_Y = 231
    COSA_TBL_RX_IQ_PH_X = 232
    COSA_TBL_RX_IQ_PH_Y = 233
    COSA_TBL_EN_DEFAULT_VALUE = 234
    COSA_TBL_PH_XP = 235
    COSA_TBL_PH_XI = 236
    COSA_TBL_PH_XQ = 237
    COSA_TBL_PH_YP = 238
    COSA_TBL_PH_YI = 239
    COSA_TBL_PH_YQ = 240
    CALI_TBL = 241
    CTRL_TBL = 242
    BIAS_TBL = 243
    ABC_TBL = 244
    OSNR_TBL = 245
    POR_TBL = 246
    DSP_TBL = 247
    COSA_TBL = 248
    ANY_THING_NEW = 249
    ID_MAX = 250


    def __init__(self, broker):
        self._b = broker
        self._config = Config(broker)
    def get_env(self, key):
        # if not str.isascii(key)
        #     return
        while not self._b.cdb1_idle():
            time.sleep(0.1)
            pass
        self._b.twi_sbw(126, b'\x00\x9f')
        cmd = bytearray(b'\x80\x00\x00\x00\x12\x00\x00\x00\x0f\x0d\x00\x00')
        cmd[-1] = len(key)
        cmd += bytearray(key)
        cmd[132-128] = 4 + int(len(key))
        cmd[133-128] = self._b.cdb_chkcode(cmd)
        self._b.twi_sbw(130, cmd[2:])
        self._b.twi_sbw(128, cmd[:2])
        time.sleep(0.1)
        while self._b.cdb1_cip():
            time.sleep(0.1)
            pass
        if self._b.cdb1_success():
            value_buf = bytearray()
            buf_len = ((int(self._b.twi_rr(130)) >> 8) & 0xff) | (int(self._b.twi_rr(131)) & 0xff)
            pages = buf_len // 128
            if buf_len % 128:
                pages += 1
            for i in range(pages):
                change_page_cmd = bytearray(b'\x00\xa0')
                change_page_cmd[-1] = 0xa0 + i
                self._b.twi_sbw(126, change_page_cmd)
                time.sleep(0.1)
                if buf_len >= 128:
                    value_buf += self._b.twi_srr(128, 128)
                    buf_len -= 128
                else:
                    value_buf += self._b.twi_srr(128, buf_len)
                time.sleep(0.1)
            return value_buf
        
    def set_env(self, key, value_buf):
        # if not str.isascii(key)
        #     return
        buf_len = int(len(value_buf))
        print(buf_len)
        if(not(buf_len%4 == 0)):
            buf_len += (4 - buf_len%4)
        print(buf_len)
        if buf_len > 128:
            return
        while not self._b.cdb1_idle():
            time.sleep(0.1)
            pass
        self._b.twi_sbw(126, b'\x00\x9f')
        cmd = bytearray(b'\x80\x00\x00\x00\x05\x00\x00\x00\x0f\x0d\x01\x00\x00\x00\x00\x00')
        cmd[-5] = len(key)
        cmd[-4] = (buf_len >> 24) & 0xff
        cmd[-3] = (buf_len >> 16) & 0xff
        cmd[-2] = (buf_len >> 8) & 0xff
        cmd[-1] = buf_len & 0xff
        cmd += bytearray(key)
        cmd[2] = (buf_len >> 8) & 0xff #EPL MSB
        cmd[3] = buf_len & 0xff #EPL LSB
        cmd[132-128] = 8 + int(len(key))
        cmd[133-128] = self._b.cdb_chkcode(cmd)
        print(cmd)
        change_page_cmd = bytearray(b'\x00\xa0')
        self._b.twi_sbw(126, change_page_cmd)
        time.sleep(0.1)
        self._b.twi_sbw(128, value_buf[0:buf_len+1])
        time.sleep(0.1)

        self._b.twi_sbw(126, b'\x00\x9f')
        time.sleep(0.1)
        self._b.twi_sbw(130, cmd[2:])
        self._b.twi_sbw(128, cmd[:2])
        time.sleep(0.1)
        while self._b.cdb1_cip():
            time.sleep(0.1)
            pass

    def del_env(self, key):
        while not self._b.cdb1_idle():
            time.sleep(0.1)
            pass
        self._b.twi_sbw(126, b'\x00\x9f')
        cmd = bytearray(b'\x80\x00\x00\x00\x12\x00\x00\x00\x0f\x0d\x02\x00')
        cmd[-1] = len(key)
        cmd += bytearray(key)
        cmd[132-128] = 4 + int(len(key))
        cmd[133-128] = self._b.cdb_chkcode(cmd)
        self._b.twi_sbw(130, cmd[2:])
        self._b.twi_sbw(128, cmd[:2])
        time.sleep(0.1)
        while self._b.cdb1_cip():
            time.sleep(0.1)
            pass
        
    def del_env_all(self):
        for i in range(KeyID.ID_MAX.value):
            i = struct.pack('<I',i)
            self.del_env(i)


    def log_output_all(self):
        while not self._b.cdb1_idle():
            time.sleep(0.1)
            pass
        self._b.twi_sbw(126, b'\x00\x9f')
        cmd = bytearray(b'\x80\x00\x00\x00\x12\x00\x00\x00\x0f\x0d\x02\x00')


    def log_clean(self):
        pass

    def log_get_used_size(self):
        pass

    def save(self):
        if not(self._config.Version == 26):
            print("Please upgrade the old cfg to Version 0p26 first")
            return
        hifc_coef_enable_params_dsp = bytearray()
        hifc_coef_enable_params_dsp1 = bytearray()
        hifc_coef_enable_params_dsp2 = bytearray()
        hifc_coef_enable_params_dsp3 = bytearray()
        hifc_coef_enable_params_dsp4 = bytearray()
        hifc_coef_enable_params_dsp5 = bytearray()
        hifc_coef_enable_params_dsp6 = bytearray()
        hifc_coef_enable_params_dsp7 = bytearray()
        hifc_coef_lane_coefficients_dsp = bytearray()
        hifc_coef_lane_coefficients_dsp1 = bytearray()
        hifc_coef_lane_coefficients_dsp2 = bytearray()
        hifc_coef_lane_coefficients_dsp3 = bytearray()
        hifc_coef_lane_coefficients_dsp4 = bytearray()
        hifc_coef_lane_coefficients_dsp5 = bytearray()
        hifc_coef_lane_coefficients_dsp6 = bytearray()
        hifc_coef_lane_coefficients_dsp7 = bytearray()
        hifc_coef_lane_low_eye_dsp = bytearray()
        hifc_coef_lane_low_eye_dsp1 = bytearray()
        hifc_coef_lane_low_eye_dsp2 = bytearray()
        hifc_coef_lane_low_eye_dsp3 = bytearray()
        hifc_coef_lane_low_eye_dsp4 = bytearray()
        hifc_coef_lane_low_eye_dsp5 = bytearray()
        hifc_coef_lane_low_eye_dsp6 = bytearray()
        hifc_coef_lane_low_eye_dsp7 = bytearray()
        hifc_coef_lane_high_eye_dsp = bytearray()
        hifc_coef_lane_high_eye_dsp1 = bytearray()
        hifc_coef_lane_high_eye_dsp2 = bytearray()
        hifc_coef_lane_high_eye_dsp3 = bytearray()
        hifc_coef_lane_high_eye_dsp4 = bytearray()
        hifc_coef_lane_high_eye_dsp5 = bytearray()
        hifc_coef_lane_high_eye_dsp6 = bytearray()
        hifc_coef_lane_high_eye_dsp7 = bytearray()
        for i,entry in enumerate(self._config.DSP_PARAMETERS_V0P26):
            dsp_params = bytearray()
            if (fnmatch(entry[0], 'lane?_enable')):
                hifc_coef_enable_params_dsp += struct.pack(entry[1], self._config.Params['DSP'][entry[0]])
                hifc_coef_enable_params_dsp1 += struct.pack(entry[1], self._config.Params['DSP2'][entry[0]])
                hifc_coef_enable_params_dsp2 += struct.pack(entry[1], self._config.Params['DSP3'][entry[0]])
                hifc_coef_enable_params_dsp3 += struct.pack(entry[1], self._config.Params['DSP4'][entry[0]])
                hifc_coef_enable_params_dsp4 += struct.pack(entry[1], self._config.Params['DSP5'][entry[0]])
                hifc_coef_enable_params_dsp5 += struct.pack(entry[1], self._config.Params['DSP6'][entry[0]])
                hifc_coef_enable_params_dsp6 += struct.pack(entry[1], self._config.Params['DSP7'][entry[0]])
                hifc_coef_enable_params_dsp7 += struct.pack(entry[1], self._config.Params['DSP8'][entry[0]])
                # print(self.DSP_TBL_LANE_HIFC_ENABLE,hifc_coef_enable_params_dsp,self._config.Params['DSP'][entry[0]])
                # print(self.DSP_TBL_LANE_HIFC_ENABLE,hifc_coef_enable_params_dsp7,self._config.Params['DSP8'][entry[0]])
            elif (fnmatch(entry[0], 'lane?_coefficients')):
                hifc_coef_lane_coefficients_dsp += struct.pack(entry[1], *self._config.Params['DSP'][entry[0]])
                hifc_coef_lane_coefficients_dsp1 += struct.pack(entry[1], *self._config.Params['DSP2'][entry[0]])
                hifc_coef_lane_coefficients_dsp2 += struct.pack(entry[1], *self._config.Params['DSP3'][entry[0]])
                hifc_coef_lane_coefficients_dsp3 += struct.pack(entry[1], *self._config.Params['DSP4'][entry[0]])
                hifc_coef_lane_coefficients_dsp4 += struct.pack(entry[1], *self._config.Params['DSP5'][entry[0]])
                hifc_coef_lane_coefficients_dsp5 += struct.pack(entry[1], *self._config.Params['DSP6'][entry[0]])
                hifc_coef_lane_coefficients_dsp6 += struct.pack(entry[1], *self._config.Params['DSP7'][entry[0]])
                hifc_coef_lane_coefficients_dsp7 += struct.pack(entry[1], *self._config.Params['DSP8'][entry[0]])
                # print(self.DSP_TBL_LANE_HIFC_COEF,hifc_coef_lane_coefficients_dsp,self._config.Params['DSP'][entry[0]])
                # print(self.DSP_TBL_LANE_HIFC_COEF,hifc_coef_lane_coefficients_dsp7,self._config.Params['DSP8'][entry[0]])
            elif (fnmatch(entry[0], 'lane?_low_eye')):
                pass
                hifc_coef_lane_low_eye_dsp += struct.pack(entry[1], self._config.Params['DSP'][entry[0]])
                hifc_coef_lane_low_eye_dsp1 += struct.pack(entry[1], self._config.Params['DSP2'][entry[0]])
                hifc_coef_lane_low_eye_dsp2 += struct.pack(entry[1], self._config.Params['DSP3'][entry[0]])
                hifc_coef_lane_low_eye_dsp3 += struct.pack(entry[1], self._config.Params['DSP4'][entry[0]])
                hifc_coef_lane_low_eye_dsp4 += struct.pack(entry[1], self._config.Params['DSP5'][entry[0]])
                hifc_coef_lane_low_eye_dsp5 += struct.pack(entry[1], self._config.Params['DSP6'][entry[0]])
                hifc_coef_lane_low_eye_dsp6 += struct.pack(entry[1], self._config.Params['DSP7'][entry[0]])
                hifc_coef_lane_low_eye_dsp7 += struct.pack(entry[1], self._config.Params['DSP8'][entry[0]])            
            elif (fnmatch(entry[0], 'lane?_high_eye')):
                pass
                hifc_coef_lane_high_eye_dsp += struct.pack(entry[1], self._config.Params['DSP'][entry[0]])
                hifc_coef_lane_high_eye_dsp1 += struct.pack(entry[1], self._config.Params['DSP2'][entry[0]])
                hifc_coef_lane_high_eye_dsp2 += struct.pack(entry[1], self._config.Params['DSP3'][entry[0]])
                hifc_coef_lane_high_eye_dsp3 += struct.pack(entry[1], self._config.Params['DSP4'][entry[0]])
                hifc_coef_lane_high_eye_dsp4 += struct.pack(entry[1], self._config.Params['DSP5'][entry[0]])
                hifc_coef_lane_high_eye_dsp5 += struct.pack(entry[1], self._config.Params['DSP6'][entry[0]])
                hifc_coef_lane_high_eye_dsp6 += struct.pack(entry[1], self._config.Params['DSP7'][entry[0]])
                hifc_coef_lane_high_eye_dsp7 += struct.pack(entry[1], self._config.Params['DSP8'][entry[0]]) 
            elif (4 == entry[2]):
                dsp_params += struct.pack(entry[1], self._config.Params['DSP'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP2'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP3'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP4'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP5'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP6'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP7'][entry[0]]) +\
                              struct.pack(entry[1], self._config.Params['DSP8'][entry[0]])
                self.set_env(struct.pack('<I', self.DSP_TBL_OTHER_CONTROL + i), dsp_params)
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP2'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP3'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP4'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP5'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP6'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP7'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,self._config.Params['DSP8'][entry[0]])
            else:
                dsp_params += struct.pack(entry[1], *self._config.Params['DSP'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP2'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP3'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP4'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP5'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP6'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP7'][entry[0]]) +\
                              struct.pack(entry[1], *self._config.Params['DSP8'][entry[0]])                
                self.set_env(struct.pack('<I', self.DSP_TBL_OTHER_CONTROL + i), dsp_params)
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP2'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP3'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP4'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP5'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP6'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP7'][entry[0]])
                # print(self.DSP_TBL_OTHER_CONTROL + i,dsp_params,*self._config.Params['DSP8'][entry[0]])
            self.set_env(struct.pack('<I', self.DSP_TBL_LANE_HIFC_ENABLE), hifc_coef_enable_params_dsp +\
                                                                           hifc_coef_enable_params_dsp1 +\
                                                                           hifc_coef_enable_params_dsp2 +\
                                                                           hifc_coef_enable_params_dsp3 +\
                                                                           hifc_coef_enable_params_dsp4 +\
                                                                           hifc_coef_enable_params_dsp5 +\
                                                                           hifc_coef_enable_params_dsp6 +\
                                                                           hifc_coef_enable_params_dsp7)
            self.set_env(struct.pack('<I', self.DSP_TBL_LANE_HIFC_COEF),   hifc_coef_lane_coefficients_dsp +\
                                                                           hifc_coef_lane_coefficients_dsp1 +\
                                                                           hifc_coef_lane_coefficients_dsp2 +\
                                                                           hifc_coef_lane_coefficients_dsp3 +\
                                                                           hifc_coef_lane_coefficients_dsp4 +\
                                                                           hifc_coef_lane_coefficients_dsp5 +\
                                                                           hifc_coef_lane_coefficients_dsp6 +\
                                                                           hifc_coef_lane_coefficients_dsp7)
            self.set_env(struct.pack('<I', self.DSP_TBL_LANE_HIFC_LOW_EYE), hifc_coef_lane_low_eye_dsp +\
                                                                           hifc_coef_lane_low_eye_dsp1 +\
                                                                           hifc_coef_lane_low_eye_dsp2 +\
                                                                           hifc_coef_lane_low_eye_dsp3 +\
                                                                           hifc_coef_lane_low_eye_dsp4 +\
                                                                           hifc_coef_lane_low_eye_dsp5 +\
                                                                           hifc_coef_lane_low_eye_dsp6 +\
                                                                           hifc_coef_lane_low_eye_dsp7)
            self.set_env(struct.pack('<I', self.DSP_TBL_LANE_HIFC_HIGH_EYE), hifc_coef_lane_high_eye_dsp +\
                                                                           hifc_coef_lane_high_eye_dsp1 +\
                                                                           hifc_coef_lane_high_eye_dsp2 +\
                                                                           hifc_coef_lane_high_eye_dsp3 +\
                                                                           hifc_coef_lane_high_eye_dsp4 +\
                                                                           hifc_coef_lane_high_eye_dsp5 +\
                                                                           hifc_coef_lane_high_eye_dsp6 +\
                                                                           hifc_coef_lane_high_eye_dsp7)
        for i,entry in enumerate(self._config.DAC_PARAMETERS):
            dac_parameters = bytearray()
            if (4 == entry[2]):
                dac_parameters += struct.pack(entry[1], self.Params['DAC'][entry[0]])
                self.set_env(struct.pack('<I', self.DSP_TBL_OTHER_CONTROL + i), dsp_params)
            else:
                dac_parameters += struct.pack(entry[1], *self.Params['DAC'][entry[0]])
                self.set_env(struct.pack('<I', self.DSP_TBL_OTHER_CONTROL + i), dsp_params)

    def reload_from_old_cfg(self):
        self._config.load()
        self._config.upgrade()
        self.save()
