from .broker import Broker
import struct
import math
import time
import os

METHOD = 0 # 0:DMA_fs_70k_Parent_5.2k,  1:GPT_fs_22k_parent_1.86k, 2: DMA_fs_22k_parent_1.86k

def y_update_scale_value(temp, position):
    # result = temp / 1000
    # return "{:.1f}k".format(float(result))
    result = temp // 1000
    return "{}k".format(int(result))


def x_update_scale_value(temp, position):
    result = temp / 1000
    return "{:.1f}k".format(float(result))
    # result = temp // 1000
    # return "{}k".format(int(result))

class ABC:

    if 0 == METHOD:
        # 0:DMA_fs_70k_Parent_5.2k
        FS = 70.67e3          # fs = 160M/4/283/2 = 70.67kHZ
        ABC_I_DIV = 21.6    #period I, Freq_I = fs/21.6 = 3.272kHz
        ABC_Q_DIV = 36      #period Q, Freq_Q = fs/36 = 1.963kHzz
        ABC_P_DIV = 13.5    #period P, Freq_P = Freq_I+Freq_Q0=fs/13.5=5.235kHz

        ABC_LCM_LEN = 108
        ABC_DATA_LEN = 1080
        THETA_DEFAULT = [233, 70, 70, 233, 70, 70]
        Theta_Method = 0
    elif 1 == METHOD:
        # 1:GPT_fs_22k_parent_1.86k
        FS = 22.32e3        #fs = 80M/16/224 = 22.32kHZ
        ABC_I_DIV = 20      #period I, Freq_I =fs/20 = 1.116kHz
        ABC_Q_DIV = 30      #period Q, Freq_Q = fs/20 = 0.744kHzz
        ABC_P_DIV = 12      #period P, Freq_P = Freq_I+Freq_Q0=fs/20/12=1.860kHz

        ABC_LCM_LEN = 60
        ABC_DATA_LEN = 600

        THETA_DEFAULT = [210,10,10,210,10,10]
        Theta_Method = 1

    elif 2 == METHOD:
        # 2: DMA_fs_22k_parent_1.86k
        FS = 22.32e3        #fs = 80M/16/224 = 22.32kHZ
        ABC_I_DIV = 20      #period I, Freq_I =fs/20 = 1.116kHz
        ABC_Q_DIV = 30      #period Q, Freq_Q = fs/20 = 0.744kHzz
        ABC_P_DIV = 12      #period P, Freq_P = Freq_I+Freq_Q0=fs/20/12=1.860kHz

        ABC_LCM_LEN = 60
        ABC_DATA_LEN = 600

        THETA_DEFAULT = [90,255,255,90,255,255]
        Theta_Method = 0
    # Common params
    VGA_RATIO = 5
    phase_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
    bias_cfg_reg_list = [0xd452, 0xd44e, 0xd450, 0xd458, 0xd454, 0xd456]

    def __init__(self, broker):
        self._b = broker
        bias_list = ["PH_XP_DAC", "PH_XI_DAC", "PH_XQ_DAC", "PH_YP_DAC", "PH_YI_DAC", "PH_YQ_DAC", ]
        self._bias_aout=[]
        self._bias_default_cfg = [0.0] * 6
        from .aout import Aout
        for ph in range(6):
            self._bias_aout.append(Aout(self._b, bias_list[ph]))
        # self.get_bias_default_cfg()
        self._initialized = False
        # from .version import Version
        # ver = Version(self._b)
        # self.support_vga_gain_base = ver.active_fw_version() >= 0x01011306
        # self.support_vga_debug_gain = ver.active_fw_version() >= 0x01011201
        # self.support_demodCalcFactor = ver.active_fw_version() >= 0x01020004

    def initialize(self):
        from .version import Version
        ver = Version(self._b)
        self.support_vga_gain_base = ver.active_fw_version() >= 0x01011306
        self.support_vga_debug_gain = ver.active_fw_version() >= 0x01011201
        self.support_demodCalcFactor = ver.active_fw_version() >= 0x01020004
        self._initialized = True
    # @property
    # def setting(self):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x01)
    #     self._b.mdio_write(0x9c01, 1)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass
    #     freq_idx = self._b.mdio_read(0x9c02)
    #     ampl = self._b.mdio_read(0x9c03)
    #     theta = self._b.mdio_read(0x9c04)
    #     iter = self._b.mdio_read(0x9c05)
    #     return (freq_idx, ampl, theta, iter)

    # @setting.setter
    # def setting(self, vals):
    #     freq_idx, ampl, theta, iter = vals
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x01)
    #     self._b.mdio_write(0x9c03, freq_idx)
    #     self._b.mdio_write(0x9c04, ampl)
    #     self._b.mdio_write(0x9c05, theta)
    #     self._b.mdio_write(0x9c06, iter)
    #     self._b.mdio_write(0x9c01, 5)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    def pid_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        val1 = self._b.mdio_read(0x9c02)
        val2 = self._b.mdio_read(0x9c03)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        p = struct.unpack('<1f', b)[0]

        val1 = self._b.mdio_read(0x9c04)
        val2 = self._b.mdio_read(0x9c05)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        i = struct.unpack('<1f', b)[0]

        val1 = self._b.mdio_read(0x9c06)
        val2 = self._b.mdio_read(0x9c07)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        d = struct.unpack('<1f', b)[0]

        val1 = self._b.mdio_read(0x9c08)
        val2 = self._b.mdio_read(0x9c09)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        i_min = struct.unpack('<1f', b)[0]

        val1 = self._b.mdio_read(0x9c0a)
        val2 = self._b.mdio_read(0x9c0b)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        i_max = struct.unpack('<1f', b)[0]

        return (p, i, d, i_min, i_max)

    def pid_set(self, ph, vals):
        p, i, d, i_min, i_max = vals
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c03, ph)

        vs = struct.pack('<1f', p)
        self._b.mdio_write(0x9c04, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c05, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i)
        self._b.mdio_write(0x9c06, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c07, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', d)
        self._b.mdio_write(0x9c08, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c09, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_min)
        self._b.mdio_write(0x9c0a, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0b, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_max)
        self._b.mdio_write(0x9c0c, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0d, (vs[3] << 8) | vs[2])

        self._b.mdio_write(0x9c01, 12)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def service(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @service.setter
    def service(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def enDacSet(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x14)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @enDacSet.setter
    def enDacSet(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x14)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def polarity_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def polarity_set(self, ph, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    # def method_get(self, ph):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0c)
    #     self._b.mdio_write(0x9c03, ph)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass
    #     return self._b.mdio_read(0x9c02)

    # def method_set(self, ph, val):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0c)
    #     self._b.mdio_write(0x9c03, ph)
    #     self._b.mdio_write(0x9c04, val)
    #     self._b.mdio_write(0x9c01, 3)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    def theta_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0e)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def theta_set(self, ph, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0e)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def stage_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x10)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def stage_set(self, ph, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x10)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c04, val)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def stage_set_all(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x11)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def stage_get_all(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x11)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def range_set(self, ph, vals):
        min, max = vals
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c03, ph)

        vs = struct.pack('<1f', min)
        self._b.mdio_write(0x9c04, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c05, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', max)
        self._b.mdio_write(0x9c06, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c07, (vs[3] << 8) | vs[2])

        self._b.mdio_write(0x9c01, 6)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def range_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        val1 = self._b.mdio_read(0x9c02)
        val2 = self._b.mdio_read(0x9c03)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        min = struct.unpack('<1f', b)[0]

        val1 = self._b.mdio_read(0x9c04)
        val2 = self._b.mdio_read(0x9c05)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        max = struct.unpack('<1f', b)[0]

        return (min, max)

    # def step_set(self, ph, val):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x06)
    #     self._b.mdio_write(0x9c03, ph)

    #     vs = struct.pack('<1f', val)
    #     self._b.mdio_write(0x9c04, (vs[1] << 8) | vs[0])
    #     self._b.mdio_write(0x9c05, (vs[3] << 8) | vs[2])

    #     self._b.mdio_write(0x9c01, 4)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    # def step_get(self, ph):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x06)
    #     self._b.mdio_write(0x9c03, ph)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    #     val1 = self._b.mdio_read(0x9c02)
    #     val2 = self._b.mdio_read(0x9c03)
    #     b = bytearray()
    #     b.append(val1 & 0xff)
    #     b.append(val1 >> 8)
    #     b.append(val2 & 0xff)
    #     b.append(val2 >> 8)
    #     step = struct.unpack('<1f', b)[0] 

    #     return step

    # @property
    # def algo(self):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x07)
    #     self._b.mdio_write(0x9c01, 1)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass
    #     return self._b.mdio_read(0x9c02)

    # @algo.setter
    # def algo(self, val):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x07)
    #     self._b.mdio_write(0x9c03, val)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    # def dither_set(self, ch, ph, freq, ampl):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x08)
    #     self._b.mdio_write(0x9c03, ch)
    #     self._b.mdio_write(0x9c04, ph)
    #     self._b.mdio_write(0x9c05, freq)
    #     self._b.mdio_write(0x9c06, ampl)
    #     self._b.mdio_write(0x9c01, 5)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    # def dither_get(self, ch):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x08)
    #     self._b.mdio_write(0x9c03, ch)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass
    #     return self._b.mdio_read(0x9c02)

    @property
    def dither(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @dither.setter
    def dither(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    # def demod(self, m):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0a)
    #     self._b.mdio_write(0x9c03, m)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    #     val1 = self._b.mdio_read(0x9c02)
    #     val2 = self._b.mdio_read(0x9c03)
    #     b = bytearray()
    #     b.append(val1 & 0xff)
    #     b.append(val1 >> 8)
    #     b.append(val2 & 0xff)
    #     b.append(val2 >> 8)
    #     sin = struct.unpack('<1f', b)[0] 

    #     val1 = self._b.mdio_read(0x9c04)
    #     val2 = self._b.mdio_read(0x9c05)
    #     b = bytearray()
    #     b.append(val1 & 0xff)
    #     b.append(val1 >> 8)
    #     b.append(val2 & 0xff)
    #     b.append(val2 >> 8)
    #     cos = struct.unpack('<1f', b)[0]  

    #     root = math.sqrt(sin**2 + cos**2)
    #     return sin, cos, root

    # def demod_table(self, m):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x0f)
    #     self._b.mdio_write(0x9c03, m)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass

    #     data = []
    #     length = self._b.mdio_read(0x9c01)
    #     for i in range(int(length/2)):
    #         val1 = self._b.mdio_read(0x9c02 + i*2)
    #         val2 = self._b.mdio_read(0x9c03 + i*2)
    #         b = bytearray()
    #         b.append(val1 & 0xff)
    #         b.append(val1 >> 8)
    #         b.append(val2 & 0xff)
    #         b.append(val2 >> 8)
    #         data.append(struct.unpack('<1f', b)[0]) 
    #     return data

    def curr_demod(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0b)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        demod = self._b.mdio_read_float(0x9c02, 0)
        return demod
        # val1 = self._b.mdio_read(0x9c02)
        # val2 = self._b.mdio_read(0x9c03)
        # b = bytearray()
        # b.append(val1 & 0xff)
        # b.append(val1 >> 8)
        # b.append(val2 & 0xff)
        # b.append(val2 >> 8)
        # return struct.unpack('<1f', b)[0]

    # def dma_demod_table(self, ph):
    #     while not self._b.ddb_idle():
    #         pass
    #     self._b.mdio_write(0x9c02, 0x16)
    #     self._b.mdio_write(0x9c03, ph)
    #     self._b.mdio_write(0x9c01, 2)
    #     self._b.mdio_write(0x9c00, 0x0f08)
    #     while self._b.ddb_cip():
    #         pass
    #
    #     data = []
    #     length = self._b.mdio_read(0x9c01)
    #     for i in range(length):
    #         val1 = self._b.mdio_read(0x9c02 + i)
    #         data.append(val1)
    #     return data

    def dma_demod_table(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x16)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        data = []
        demod_data_length = self._b.mdio_read(0x9c01)//2
        for i in range(demod_data_length):
            val = self._b.mdio_read_float(0x9c02 + i*2, 0)
            data.append(val)
        return data

    def target_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0d)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        val1 = self._b.mdio_read(0x9c02)
        val2 = self._b.mdio_read(0x9c03)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        return struct.unpack('<1f', b)[0]

    def target_set(self, ph, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0d)
        self._b.mdio_write(0x9c03, ph)

        vs = struct.pack('<1f', val)
        self._b.mdio_write(0x9c04, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c05, (vs[3] << 8) | vs[2])

        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
    #  ABC DEBUG 
    MAX_LOG_COUNT_1CYCLE = 2 * (512 - 5) // 32  # _regs[3]~_regs[509], _regs[510,511] reserved for CRC
    LOG_SIZE = 32
    MAX_DATA_COUNT_1CYCLE = [2 * (512 - 5) // 2, 2 * (512 - 5) // 4]  # _regs[3]~_regs[509], _regs[510,511] reserved for CRC
    DEMOD_DATA_SIZE = [2,4]

    def refresh_log(self):
        self.log_clear()
        self.log_enable = 1
        while 0 != self.log_enable:
            time.sleep(1)
        print("finished, log_length = {}".format(self.log_length()))

    def refresh_demod_tab(self):
        self.demod_tab_clear()
        self.demod_copy_enable = 1
        while 0 != self.demod_copy_enable:
            time.sleep(1)
        print("demod data refresh finished")

    def log_clear(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x17)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def demod_tab_clear(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x18)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    # abc.exportAlllog(log_dir='../Release/ABC_Debug')
    def exportAlllog(self, log_dir=None):
        time_start = time.time()
        result_list = self.read_all_log()
        if log_dir == None:
            log_dir = "../../Release/ABC_Debug"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        from .version import Version
        run_ver = Version(self._b)
        file_name = "abc_log_SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                                 hex(run_ver.active_fw_version()),
                                                                                 time.strftime("%Y%m%d-%H-%M-%S"))
        # print(file_name)
        file_path = os.path.join(log_dir, file_name)
        print(file_path)
        log_file = open(file_path,'w')
        log_file.write('time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,'
                       'time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,'
                       'time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,'
                       'time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,'
                       'time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,'
                       'time_tick, loop_id, phase_id, phase_bias, sine_demod, cosine_demod, curr_demod, converged,\n')
        #sort the result in phase
        result_ph_dict = {}
        for ph in range(6):
            result_ph_dict[ph] =[]
        for result in result_list:
            ph = result["phase_id"]
            result_ph_dict[ph].append(result)
        max_ph_len = len(result_ph_dict[0])
        for ph in range(6):
            print("ph:{},length:{}".format(ph,len(result_ph_dict[ph])))
            if max_ph_len < len(result_ph_dict[ph]):
                max_ph_len = len(result_ph_dict[ph])
        for line_idx in range(max_ph_len):
            line=''
            for ph in range(6):
                if line_idx < len(result_ph_dict[ph]):
                    info_ph = result_ph_dict[ph][line_idx]
                    if {} != info_ph:
                        line += '{},{},{},{},{},{},{},{},'.format(
                        info_ph["time_tick"],
                        info_ph["loop_id"],
                        info_ph["phase_id"],
                        info_ph["phase_bias"],
                        info_ph["sine_demod"],
                        info_ph["cosine_demod"],
                        info_ph["curr_demod"],
                        info_ph["converged"])
                    else:
                        line += ' , , , , , , , ,'
                else:
                    line += ' , , , , , , , ,'
            line +='\n'
            log_file.write(line)
            log_file.flush()
        log_file.close()
        print("Export finished, time used = {:.3f} s".format(time.time() - time_start))

        # idx = 0
        # for result in result_list:
        #     log_file.write('{},{},{},{},{},{},{},{},'.format(
        #         result["time_tick"],
        #         result["loop_id"],
        #         result["phase_id"],
        #         result["phase_bias"],
        #         result["sine_demod"],
        #         result["cosine_demod"],
        #         result["curr_demod"],
        #         result["converged"]
        #     ))
        #     log_file.flush()
        #     idx +=1
        #     if 6==idx:
        #         log_file.write('\n')
        #         idx = 0
        # log_file.close()
        # print("Export finished, time used = {:.3f} s".format(time.time() - time_start))

    def read_all_log(self):
        log_info = []
        log_idx = 0
        log_count = self.MAX_LOG_COUNT_1CYCLE
        ret = self.read_log(log_idx, log_count)
        remain_count = ret["remain_count"]
        log_count = ret["log_count"]
        log_info += (ret["log_info"])
        print("remain_count:{} ".format(remain_count))
        while remain_count > 0:
            log_idx += log_count
            ret = self.read_log(log_idx, log_count)
            remain_count = ret["remain_count"]
            log_info += (ret["log_info"])
            print("remain_count:{} ".format(remain_count))
        return log_info

    def read_count_log(self, count):
        log_info = []
        log_idx = 0
        log_count = self.MAX_LOG_COUNT_1CYCLE if count > self.MAX_LOG_COUNT_1CYCLE else count
        ret = self.read_log(log_idx, log_count)
        remain_count = ret["remain_count"]
        log_count = ret["log_count"]
        log_info += (ret["log_info"])
        count -= log_count
        print("left:{},remain_count:{} ".format(count, remain_count))
        while remain_count > 0 and count > 0:
            log_idx += log_count
            log_count = self.MAX_LOG_COUNT_1CYCLE if count > self.MAX_LOG_COUNT_1CYCLE else count
            ret = self.read_log(log_idx, log_count)
            remain_count = ret["remain_count"]
            log_count = ret["log_count"]
            log_info += (ret["log_info"])
            count -= log_count
            print("left:{},remain_count:{} ".format(count, remain_count))

        return log_info

    def read_log(self, idx_offset, count):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x19)
        self._b.mdio_write(0x9c03, idx_offset)
        self._b.mdio_write(0x9c04, count)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        result = {}
        data_len = self._b.mdio_read(0x9c01)
        if data_len < 1:
            print("command error")
            return
        log_reg_size = self.LOG_SIZE//2
        log_count = (data_len - 1) // log_reg_size  # 1 log record using 32bytes(16 regs)
        result["log_count"] = log_count
        result["remain_count"] = self._b.mdio_read(0x9c02)
        ret = []
        for i in range(log_count):
            data = self._b.mdio_read_bytearray(0x9c03 + i * log_reg_size, log_reg_size)  # 1 log record using 32bytes(16 regs)
            ret.append(self.get_log_info(data))
        # for item in ret:
        #     print(item)
        result["log_info"] = ret
        return result

    def get_log_info(self, data):  # data: bytearray(),len = 32
        result = {}
        time_tick = struct.unpack('<f', data[0:4])[0]
        phase_bias = struct.unpack('<f', data[4:8])[0]
        sine_demod = struct.unpack('<f', data[8:12])[0]
        cosine_demod = struct.unpack('<f', data[12:16])[0]
        curr_demod = struct.unpack('<f', data[16:20])[0]
        loop_id = struct.unpack('<H', data[20:22])[0]
        phase_id = struct.unpack('<B', data[22:23])[0]
        converged = struct.unpack('<B', data[23:24])[0]
        vgar = struct.unpack('<H', data[24:26])[0]
        result['time_tick'] = time_tick
        result['phase_bias'] = phase_bias
        result['sine_demod'] = sine_demod
        result['cosine_demod'] = cosine_demod
        result['curr_demod'] = curr_demod
        result['loop_id'] = loop_id
        result['phase_id'] = phase_id
        result['converged'] = converged
        result['vgar'] = vgar
        # print(result)
        return result

    @property
    def log_enable(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1a)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @log_enable.setter
    def log_enable(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1a)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def log_length(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1b)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        if 1 != self._b.mdio_read(0x9c01):
            print("read error")
            return
        return self._b.mdio_read(0x9c02)

    # abc.exportAlldemod(log_dir='../Release/ABC_Debug')
    def exportAlldemod(self, log_dir=None,log_file_name=None):
        time_start = time.time()
        ph_name = ['XP','XI','XQ','YP','YI','YQ']
        demod_ph = self.demod_tab_phase
        print("get phase({}) demod adc data".format(demod_ph))
        result_list0 = self.read_all_demod(0)
        print("get phase({}) demod filter data".format(demod_ph))
        result_list1 = self.read_all_demod(1)
        if log_dir == None:
            log_dir = "../../Release/ABC_Debug"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        from .version import Version
        run_ver = Version(self._b)
        if log_file_name == None:
            log_file_name="abc_demod_SN({})_FW({})_{}_{}.csv".format(self._b.get_module_sn(),
                                                                    hex(run_ver.active_fw_version()),
                                                                    ph_name[demod_ph],
                                                                    time.strftime("%Y%m%d-%H-%M-%S"))
        file_path = os.path.normpath(os.path.join(log_dir, log_file_name))
        log_file = open(file_path,'w')
        log_file.write('phase, demod_adc({}), demod_filter({}),\n'.format(ph_name[demod_ph], ph_name[demod_ph]))
        len0 = len(result_list0)
        len1 = len(result_list1)
        if len0 != len1:
            print("data length error")
            return
        for idx in range(len0):
            log_file.write('{},{},{},\n'.format(
                demod_ph,
                result_list0[idx],
                result_list1[idx],
            ))
            log_file.flush()
        log_file.close()
        print("Export finished, ({}), time used = {:.3f} s".format(file_path, time.time() - time_start))
        return file_path

    def read_all_demod(self, type): # type 0, uint16_t, type 1: float
        data_info = []
        data_idx = 0
        data_count = self.MAX_DATA_COUNT_1CYCLE[type]
        ret = self.read_demod(data_idx, data_count,type)
        remain_count = ret["remain_count"]
        data_count = ret["data_count"]
        data_info += (ret["data_info"])
        print("remain_count:{} ".format(remain_count))
        while remain_count > 0:
            data_idx += data_count
            ret = self.read_demod(data_idx, data_count,type)
            remain_count = ret["remain_count"]
            data_info += (ret["data_info"])
            print("remain_count:{} ".format(remain_count))
        return data_info

    def read_count_demod(self, count, type):
        data_info = []
        data_idx = 0
        data_count = self.MAX_DATA_COUNT_1CYCLE[type] if count > self.MAX_DATA_COUNT_1CYCLE[type] else count
        ret = self.read_demod(data_idx, data_count,type)
        remain_count = ret["remain_count"]
        data_count = ret["data_count"]
        data_info += (ret["data_info"])
        count -= data_count
        print("left:{},remain_count:{} ".format(count, remain_count))
        while remain_count > 0 and count > 0:
            data_idx += data_count
            data_count = self.MAX_DATA_COUNT_1CYCLE[type] if count > self.MAX_DATA_COUNT_1CYCLE[type] else count
            ret = self.read_demod(data_idx, data_count,type)
            remain_count = ret["remain_count"]
            data_count = ret["data_count"]
            data_info += (ret["data_info"])
            count -= data_count
            print("left:{},remain_count:{} ".format(count, remain_count))

        return data_info

    def read_demod(self, idx_offset, count, data_type):
        # if count > self.MAX_DATA_COUNT_1CYCLE[type]:
        #     print("error count")
        #     return 0
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1c)
        self._b.mdio_write(0x9c03, idx_offset)
        self._b.mdio_write(0x9c04, count)
        self._b.mdio_write(0x9c05, data_type)
        self._b.mdio_write(0x9c01, 4)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        result = {}
        data_len = self._b.mdio_read(0x9c01)
        if data_len < 1:
            print("command error")
            return
        data_reg_size = [self.DEMOD_DATA_SIZE[0]//2, self.DEMOD_DATA_SIZE[1]//2]  # type0, uint16_t, 16bits(1reg); type1, float 32bits(2reg)
        data_count = (data_len - 1) // data_reg_size[data_type]  # 1 data record using 4bytes(2 regs)
        result["data_count"] = data_count
        result["remain_count"] = self._b.mdio_read(0x9c02)
        ret = []
        for i in range(data_count):
            data = self._b.mdio_read_bytearray(0x9c03 + i * data_reg_size[data_type], data_reg_size[data_type])
            ret.append(self.get_demod_data_info(data, data_type))
        # for item in ret:
        #     print(item)
        result["data_info"] = ret
        return result

    def get_demod_data_info(self, data, data_type):  # data: type 0: uint16_t, type1: float
        if(data_type > 1):
            print("error type")
            return 0
        unpack_type = ['<H','<f']
        ret = struct.unpack(unpack_type[data_type], data)[0]

        return ret

    @property
    def demod_copy_enable(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1d)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @demod_copy_enable.setter
    def demod_copy_enable(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1d)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def demod_tab_phase(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1e)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @demod_tab_phase.setter
    def demod_tab_phase(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1e)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def export_transient_demod_tab(self, ph, offset=0.1,log_dir='../Release/ABC_Debug/Trans',log_file_name=None):
        self.demod_tab_phase = ph
        bias_list = [ "PH_XP_DAC","PH_XI_DAC","PH_XQ_DAC","PH_YP_DAC","PH_YI_DAC","PH_YQ_DAC",]
        from .aout import Aout
        bias_aout = Aout(self._b, bias_list[ph])
        bias_aout.aval = bias_aout.aval + offset # 0.1v offset
        self.refresh_demod_tab()
        self.exportAlldemod(log_dir=log_dir,log_file_name=log_file_name)

    def export_transient_log(self, ph, offset=0.1,log_dir='../Release/ABC_Debug/Trans'):
        # self.demod_tab_phase = ph
        bias_list = [ "PH_XP_DAC","PH_XI_DAC","PH_XQ_DAC","PH_YP_DAC","PH_YI_DAC","PH_YQ_DAC",]
        from .aout import Aout
        bias_aout = Aout(self._b, bias_list[ph])
        bias_aout.aval = bias_aout.aval + offset #
        self.refresh_log()
        self.exportAlllog(log_dir=log_dir)

    def export_stable_demod_tab(self, ph, log_dir='../Release/ABC_Debug/Stable',log_file_name=None):
        self.demod_tab_phase = ph
        self.refresh_demod_tab()
        self.exportAlldemod(log_dir=log_dir,log_file_name=log_file_name)

    def export_stable_log(self,log_dir='../Release/ABC_Debug/Stable'):
        self.refresh_log()
        self.exportAlllog(log_dir=log_dir)

    def read_demod_tab(self,csv_path):
        import csv
        demod_filter = []
        demod_adc = []
        phase = 0
        with open(csv_path) as f:
            f_csv = csv.reader(f)
            header = next(f_csv)
            for idx, row in enumerate(f_csv):
                demod_adc.append(float(row[1]))
                demod_filter.append(float(row[2]))
                if idx == 0:
                    phase = int(row[0])
        # get demod in FW
        demod_sin_fw = demod_filter[0]
        demod_cos_fw = demod_filter[1]
        # clear demod in FW
        demod_filter[0] = 0
        demod_filter[1] = 0
        return demod_adc, demod_filter, phase, demod_sin_fw, demod_cos_fw

    def get_freq_domain(self, data, fs=FS):
        gain = len(data)/2
        import numpy as np
        freq_filter = np.fft.fft(data)
        freq_filter = abs(freq_filter[0:int(len(freq_filter) / 2)])  # only select 1/2 data(0: fs/2)
        freq_normalization = freq_filter / gain  # normalization
        xfF = np.linspace(0, fs / 2, len(freq_filter))  # only select 1/2 data(0: fs/2)

        return xfF, freq_normalization

    def analyse_demod_freq_domain(self, csv_path, fs=FS, plot_en=True):
        demod_adc_raw, demod_adc_filter_origin, phase, demod_sin_fw, demod_cos_fw = self.read_demod_tab(csv_path)
        import numpy as np
        # remove dc bias
        data_adc_np = np.array(demod_adc_raw)
        mean_data = np.mean(data_adc_np)
        data_adc_ac = []
        for data in demod_adc_raw:
            data_adc_ac.append(data - mean_data)  # except dc

        xfF_raw, yF_raw = self.get_freq_domain(data_adc_ac, fs)

        xfF_filter, yF_filter = self.get_freq_domain(demod_adc_filter_origin, fs)

        if plot_en:
            import matplotlib.pyplot as plt
            from matplotlib.ticker import FuncFormatter
            from matplotlib.pyplot import MultipleLocator
            plt.plot(xfF_raw, yF_raw, 'b', xfF_filter, yF_filter, 'r',)
            plt.legend(('adc_ac_raw', 'fw_filter',), loc='upper right', fontsize=9)
            plt.title('freq domain_{}'.format(self.phase_name[phase]))
            plt.tick_params(labelsize=5)  # 调整坐标轴数字大小
            ax = plt.gca()
            ax.xaxis.set_major_locator(MultipleLocator(2500))  # 坐标轴间隔
            ax.xaxis.set_major_formatter(FuncFormatter(x_update_scale_value))  # 坐标轴数字格式
            # ax.yaxis.set_major_locator(MultipleLocator(10))  # 坐标轴间隔
            # ax.yaxis.set_major_formatter(FuncFormatter(y_update_scale_value))  # 坐标轴数字格式
            plt.savefig(csv_path.replace('.csv', '_freq_domain.png'))
            plt.close()

    def auto_catch_and_analyse_stable_demod_tab(self, ph, fs=FS, log_dir='../Release/ABC_Debug',log_file_name=None):
        #Refresh demod tab
        endacset_origin = self.enDacSet
        self.enDacSet = 0
        self.demod_tab_phase = ph
        self.refresh_demod_tab()
        self.enDacSet = endacset_origin
        from .version import Version
        run_ver = Version(self._b)
        ph_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
        if log_file_name == None:
            log_file_name="stable_demod_SN({})_FW({})_{}_{}.csv".format(self._b.get_module_sn(),
                                                                         hex(run_ver.active_fw_version()),
                                                                         ph_name[ph],
                                                                         time.strftime("%Y%m%d-%H-%M-%S"))
        log_path = self.exportAlldemod(log_dir=log_dir, log_file_name=log_file_name)

        self.analyse_demod_freq_domain(csv_path=log_path,fs=fs)

    def auto_catch_and_analyse_trans_demod_tab(self, ph, offset=0.1,fs=FS, log_dir='../Release/ABC_Debug', log_file_name=None, theta=None, cali_theta=False):
        # Refresh demod tab
        endacset_origin = self.enDacSet
        self.enDacSet = 0
        self.demod_tab_phase = ph
        bias_list = [ "PH_XP_DAC","PH_XI_DAC","PH_XQ_DAC","PH_YP_DAC","PH_YI_DAC","PH_YQ_DAC",]
        from .aout import Aout
        bias_aout = Aout(self._b, bias_list[ph])
        bias_origin = bias_aout.aval
        bias_aout.aval = bias_origin + offset # 0.1v offset
        self.refresh_demod_tab()
        bias_aout.aval = bias_origin
        self.enDacSet = endacset_origin

        from .version import Version
        run_ver = Version(self._b)
        ph_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
        if log_file_name == None:
            log_file_name="trans_demod_SN({})_FW({})_{}_{}v_{}.csv".format(self._b.get_module_sn(),
                                                                         hex(run_ver.active_fw_version()),
                                                                         ph_name[ph],
                                                                         offset,
                                                                         time.strftime("%Y%m%d-%H-%M-%S"))

        log_path = self.exportAlldemod(log_dir=log_dir,log_file_name=log_file_name)

        self.analyse_demod_freq_domain(csv_path=log_path,fs=fs)
        if cali_theta:
            if theta is None:
                theta = self.THETA_DEFAULT[ph]
            self.calib_theta(theta, csv_path=log_path)

    def exportDemodTab_iter(self, demod_ph,log_dir=None,log_file_name=None):

        time_start = time.time()
        ph_name = ['XP','XI','XQ','YP','YI','YQ']
        result_list = self.dma_demod_table()
        if log_dir == None:
            log_dir = "../../Release/ABC_Debug"
        # print(log_dir)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        from .version import Version
        run_ver = Version(self._b)
        if log_file_name == None:
            log_file_name="abc_demod_SN({})_FW({})_{}_{}.csv".format(self._b.get_module_sn(),
                                                                         hex(run_ver.active_fw_version()),
                                                                         ph_name[demod_ph],
                                                                         time.strftime("%Y%m%d-%H-%M-%S"))
        file_path = os.path.normpath(os.path.join(log_dir, log_file_name))
        log_file = open(file_path,'w')
        log_file.write('phase, demod_adc({}),\n'.format(ph_name[demod_ph]))
        len0 = len(result_list)
        for idx in range(len0):
            log_file.write('{},{}\n'.format(
                demod_ph,
                result_list[idx],
            ))
            log_file.flush()
        log_file.close()
        print("Export finished, ({}), time used = {:.3f} s".format(file_path, time.time() - time_start))
        return file_path

    def read_demod_tab_iter(self, csv_path):
        import csv
        demod_adc = []
        phase = 0
        with open(csv_path) as f:
            f_csv = csv.reader(f)
            header = next(f_csv)
            for idx, row in enumerate(f_csv):
                demod_adc.append(float(row[1]))
                if idx == 0:
                    phase = int(row[0])

        return demod_adc, phase

    def analyse_demod_freq_domain_iter(self, csv_path, fs=FS, plot_en=True):
        demod_raw, phase = self.read_demod_tab_iter(csv_path)
        xfF, yF = self.get_freq_domain(demod_raw, fs)
        if plot_en:
            import matplotlib.pyplot as plt
            from matplotlib.ticker import FuncFormatter
            from matplotlib.pyplot import MultipleLocator
            plt.plot(xfF, yF, 'b')
            plt.title('freq domain_{}'.format(self.phase_name[phase]))
            plt.tick_params(labelsize=7)  # 调整坐标轴数字大小
            ax = plt.gca()
            ax.xaxis.set_major_locator(MultipleLocator(5000))   # 坐标轴间隔
            ax.xaxis.set_major_formatter(FuncFormatter(x_update_scale_value))   # 坐标轴数字格式
            plt.savefig(csv_path.replace('.csv', '_freq_domain.png'))
            plt.close()

    def auto_catch_and_analyse_stable_demod_tab_iter(self, ph, fs=FS,log_dir='../Release/ABC_Debug',log_file_name=None):
        #Refresh demod tab
        service_orgin = self.service
        self.service = 0b1<<ph
        time.sleep(0.1)
        self.service = 0
        from .version import Version
        run_ver = Version(self._b)
        ph_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
        if log_file_name == None:
            log_file_name="stable_demod_SN({})_FW({})_{}_{}.csv".format(self._b.get_module_sn(),
                                                                         hex(run_ver.active_fw_version()),
                                                                         ph_name[ph],
                                                                         time.strftime("%Y%m%d-%H-%M-%S"))
        log_path = self.exportDemodTab_iter(ph, log_dir=log_dir,log_file_name=log_file_name)
        self.service = service_orgin

        self.analyse_demod_freq_domain_iter(csv_path=log_path,fs=fs)

    def auto_catch_and_analyse_trans_demod_tab_iter(self, ph, offset=0.1,fs=FS,log_dir='../Release/ABC_Debug', log_file_name=None):
        # Refresh demod tab
        service_orgin = self.service
        self.service = 0b1<<ph
        bias_list = [ "PH_XP_DAC","PH_XI_DAC","PH_XQ_DAC","PH_YP_DAC","PH_YI_DAC","PH_YQ_DAC",]
        from .aout import Aout
        bias_aout = Aout(self._b, bias_list[ph])
        bias_origin = bias_aout.aval
        bias_aout.aval = bias_origin + offset # 0.1v offset
        time.sleep(0.1)
        self.service = 0
        from .version import Version
        run_ver = Version(self._b)
        ph_name = ['XP', 'XI', 'XQ', 'YP', 'YI', 'YQ']
        if log_file_name == None:
            log_file_name="trans_demod_SN({})_FW({})_{}_{}v_{}.csv".format(self._b.get_module_sn(),
                                                                         hex(run_ver.active_fw_version()),
                                                                         ph_name[ph],
                                                                         offset,
                                                                         time.strftime("%Y%m%d-%H-%M-%S"))
        log_path = self.exportDemodTab_iter(ph, log_dir=log_dir,log_file_name=log_file_name)
        bias_aout.aval = bias_origin
        self.service = service_orgin

        self.analyse_demod_freq_domain_iter(csv_path=log_path,fs=fs)

    @property
    def gParentDemodFilterCoeff(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1f)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        reg_len = self._b.mdio_read(0x9c01)
        if(reg_len !=6):
            print("read error")
            return
        result = {}
        fDen_1 = self._b.mdio_read_float(0x9c02, 0)
        fDen_2 = self._b.mdio_read_float(0x9c04, 0)
        fGain = self._b.mdio_read_float(0x9c06, 0)
        result['fNum'] = [1.0, 0.0, -1.0]
        result['fDen'] = [1.0, fDen_1, fDen_2]
        result['fGain'] = fGain
        print(result)
        return [fDen_1, fDen_2, fGain]

    @gParentDemodFilterCoeff.setter
    def gParentDemodFilterCoeff(self,val): # val format:[-1.9238356351852417, 0.976995587348938, 0.011502210050821304]
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x1f)
        self._b.mdio_write_float(0x9c03, val[0],0)
        self._b.mdio_write_float(0x9c05, val[1], 0)
        self._b.mdio_write_float(0x9c07, val[2], 0)
        self._b.mdio_write(0x9c01, 7)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def gChildDemodFilterCoeff(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x20)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        reg_len = self._b.mdio_read(0x9c01)
        if (reg_len != 6):
            print("read error")
            return
        result = {}
        fDen_1 = self._b.mdio_read_float(0x9c02, 0)
        fDen_2 = self._b.mdio_read_float(0x9c04, 0)
        fGain = self._b.mdio_read_float(0x9c06, 0)
        result['fNum'] = [1.0, 0.0, -1.0]
        result['fDen'] = [1.0, fDen_1, fDen_2]
        result['fGain'] = fGain
        print(result)
        return [fDen_1, fDen_2, fGain]

    @gChildDemodFilterCoeff.setter
    def gChildDemodFilterCoeff(self, val):  # val format:[-1.9238356351852417, 0.976995587348938, 0.011502210050821304]
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x20)
        self._b.mdio_write_float(0x9c03, val[0], 0)
        self._b.mdio_write_float(0x9c05, val[1], 0)
        self._b.mdio_write_float(0x9c07, val[2], 0)
        self._b.mdio_write(0x9c01, 7)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def dither_amp_get(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x21)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        return self._b.mdio_read(0x9c02)

    def dither_amp_set(self, ph, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x21)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c04, val)

        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def dither_amp_set_all(self, vals):
        for i in range(6):
            self.dither_amp_set(i, vals[i])

    def dither_amp_get_all(self):
        vals = []
        for i in range(6):
            vals.append(self.dither_amp_get(i))
        return vals

    @property
    def vga_debug_gain(self):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_debug_gain:
            return 1
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x22)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @vga_debug_gain.setter
    def vga_debug_gain(self, val):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_debug_gain:
            return
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x22)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def vga_base(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x12)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @vga_base.setter
    def vga_base(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x12)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
    
    @property
    def support_debug(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x23)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02) == 0xdddd

    @property
    def vga_gain_base(self):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_gain_base:
            return self.vga_base * self.vga_debug_gain
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x24)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @vga_gain_base.setter
    def vga_gain_base(self, val):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_gain_base:
            self.vga_base= int(val / self.vga_debug_gain)
            return
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x24)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def vga_gain_base_parent(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x25)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @vga_gain_base_parent.setter
    def vga_gain_base_parent(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x25)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def demodCalcFactor_child(self):
        if not self._initialized:
            self.initialize()
        if not self.support_demodCalcFactor:
            print("unsupported")
            return 156.0
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x26)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read_float(0x9c02, 0)

    @demodCalcFactor_child.setter
    def demodCalcFactor_child(self, val):
        if not self._initialized:
            self.initialize()
        if not self.support_demodCalcFactor:
            print("unsupported")
            return
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x26)
        self._b.mdio_write_float(0x9c03, val, 0) #little endian
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    @property
    def demodCalcFactor_parent(self):
        if not self._initialized:
            self.initialize()
        if not self.support_demodCalcFactor:
            print("unsupported")
            return 156.0
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x27)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read_float(0x9c02, 0)

    @demodCalcFactor_parent.setter
    def demodCalcFactor_parent(self, val):
        if not self._initialized:
            self.initialize()
        if not self.support_demodCalcFactor:
            print("unsupported")
            return
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x27)
        self._b.mdio_write_float(0x9c03, val, 0) #little endian
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

    def get_all_demod(self):
        result={}
        for i in range(6):
            result[i] = self.curr_demod(i)
        #     print('{}={}'.format(i, result[i]), end='\t')
        # print()
        return result

    def loop_print_all_demod(self,wave_plot=False):
        from collections import deque
        import matplotlib.pyplot as plt
        data_demod = []
        color_list = ['-r', '-b', '-y', '-g', '-b', '-k']
        for i in range(6):
            data_demod.append(deque(maxlen=100))
        while 1:
            if wave_plot:
                plt.clf()
            data = self.get_all_demod()
            for ph in range(6):
                print("{:07.1f}".format(data[ph]), end='  \t')
                if wave_plot:
                    data_demod[ph].append(data[ph])
                    plt.subplot(6, 1, ph + 1)
                    plt.plot(data_demod[ph], color_list[ph])
                    plt.legend([self.phase_name[ph]], loc='upper right', fontsize=9)
            print()
            if wave_plot:
                plt.pause(0.01)

    def get_average_demod(self, cycle=10,en_print=True):
        data=[0]*6
        data_abs=[0]*6
        # data_list = [[0] * 6] * cycle
        for idx in range(cycle):
            ret=self.get_all_demod()
            for ph in range(6):
                # data_list[idx][ph] = ret[ph]
                data[ph] += (ret[ph])  
                data_abs[ph] += abs(ret[ph])  
                if en_print:
                    print("{:07.1f}".format(ret[ph]), end='  \t')
            if en_print:
                print()
        for ph in range(6):
            data[ph] /=cycle
            data_abs[ph] /=cycle
        return data,data_abs

    def wait_ready(self,timeout=60):
        self.service=0x3f
        self.enDacSet = 1
        time_start = time.time()
        while 0x3f != self.stage_get_all():
            time.sleep(1)
            if (time.time() - time_start) > timeout:
                print("wait abc ready timeout!")
                return False
        return True

    def get_all_bias(self):
        bias_aval_list=[]
        for ph in range(6):
            bias_aval_list.append(self._bias_aout[ph].aval)
        return bias_aval_list

    def set_all_bias(self, bias_list=None):
        if 6 !=len(bias_list):
            print("invalid bias list")
            return
        for ph in range(6):
            self._bias_aout[ph].aval = bias_list[ph]

    def get_all_theta(self):
        theta_list=[]
        for ph in range(6):
            theta_list.append(self.theta_get(ph))
        return theta_list

    def set_all_theta(self, theta_list=None):
        if 6 !=len(theta_list):
            print("invalid theta list")
            return
        for ph in range(6):
            self.theta_set(ph, theta_list[ph])

    # def test_demod_under_offset_and_vga_base(self, vga_base_set=1, bias_offset=0.05, cycle=10, en_print=False):
    #     if not self.wait_ready():
    #         return
    #     self.enDacSet = 0
    #     vga_base_origin = self.vga_base
    #     bias_list_origin = self.get_all_bias()
    #     bias_set_list=[]
    #     for ph in range(6):
    #         bias_set_list.append(bias_list_origin[ph] + bias_offset)
    #     self.set_all_bias(bias_set_list)
    #     time.sleep(0.1)
    # 
    #     self.vga_base = vga_base_set
    #     print("vga_base_set={}".format(vga_base_set))
    #     demod, _ = self.get_average_demod(cycle,en_print)
    # 
    #     self.vga_base=vga_base_origin
    #     self.set_all_bias(bias_list_origin)
    #     self.enDacSet = 1
    #     self.wait_ready()
    #     ret={}
    #     ret['all']=demod
    #     ret['parent_mean'] = (demod[0] + demod[3]) /2
    #     ret['child_mean'] = (demod[1] + demod[2]+ demod[4]+ demod[5]) / 4
    #     return ret

    def test_demod_under_offset_and_vga_gain_base(self, vga_gain_base_set=1, vga_type=0, bias_offset=0.05, cycle=10, en_print=False, demodFactor=156.0, en_demodfactor=False):
        if not self._initialized:
            self.initialize()
        if not self.wait_ready():
            return
        self.enDacSet = 0
        vga_gain_base_origin = self.vga_gain_base if 0==vga_type else self.vga_gain_base_parent
        # if self.support_demodCalcFactor and en_demodfactor:
        demodcalcfactor_origin = self.demodCalcFactor_child if 0==vga_type else self.demodCalcFactor_parent
        bias_list_origin = self.get_all_bias()
        bias_set_list=[]
        for ph in range(6):
            bias_set_list.append(bias_list_origin[ph] + bias_offset)
        self.set_all_bias(bias_set_list)
        time.sleep(0.8)

        if 0 == vga_type:
            self.vga_gain_base = vga_gain_base_set
            print("vga_gain_base_set={}".format(vga_gain_base_set))
            if self.support_demodCalcFactor and en_demodfactor:
                self.demodCalcFactor_child = demodFactor
                print("demodCalcFactor_child={}".format(demodFactor))
        else:
            self.vga_gain_base_parent = vga_gain_base_set
            print("vga_gain_base_parent_set={}".format(vga_gain_base_set))
            if self.support_demodCalcFactor and en_demodfactor:
                self.demodCalcFactor_parent = demodFactor
                print("demodCalcFactor_parent={}".format(demodFactor))

        demod, _ = self.get_average_demod(cycle,en_print)

        if 0 == vga_type:
            self.vga_gain_base = vga_gain_base_origin
            if self.support_demodCalcFactor and en_demodfactor:
                self.demodCalcFactor_child = demodcalcfactor_origin
        else:
            self.vga_gain_base_parent = vga_gain_base_origin
            if self.support_demodCalcFactor and en_demodfactor:
                self.demodCalcFactor_parent = demodcalcfactor_origin

        self.set_all_bias(bias_list_origin)
        self.enDacSet = 1
        self.wait_ready()
        ret={}
        ret['all']=demod
        ret['parent_mean'] = (demod[0] + demod[3]) /2
        ret['child_mean'] = (demod[1] + demod[2]+ demod[4]+ demod[5]) / 4
        return ret

    # def calib_vga_base(self,demod_tar=1000, tar_offset=300, vga_list=None, bias_offset=0.05, cycle=10, en_print=False, save_cfg=False):
    #     if not self.wait_ready():
    #         if not self.force_relock(): # try relock at vga_base==1
    #             return
    #     if vga_list is None:
    #         # vga_max = int(0xff/5/self.vga_debug_gain)
    #         # vga_list = range(1,vga_max)  # [1,2,3,4,5,6]
    #         vga_list = [1,2,3,4,5,6]
    #     if not self._b.is_vendor_verified():
    #         self._b.enter_vendor_password()
    #     print("origin vga base = {}, vga_cfg = {}".format(self.vga_base, self._b.mdio_read(0xd44b)))
    #     vga_cali_idx = 0
    #     min_offset = 0
    #     for idx, vga in enumerate(vga_list):
    #         ret_demod = self.test_demod_under_offset_and_vga_base(vga_base_set=vga, bias_offset=bias_offset, cycle=cycle, en_print=en_print)
    #         print("child_mean demod={:.1f}".format(ret_demod['child_mean']))
    #         offset = abs(ret_demod['child_mean']-demod_tar)
    #         if offset <= tar_offset:
    #             min_offset = offset
    #             vga_cali_idx = idx
    #             break
    # 
    #         if 0 == idx:
    #             min_offset = offset
    #             vga_cali_idx = idx
    #         else:
    #             if offset < min_offset:
    #                 min_offset = offset
    #                 vga_cali_idx = idx
    #     vga_base_result = vga_list[vga_cali_idx]
    #     vga_cfg_result = int(vga_list[vga_cali_idx] * 100000.0 / 0xff) + 1
    #     print("cali result: vga_base = {}, vga_cfg = {}, demod offset={:.1f}".format(vga_base_result,
    #                                                                                  vga_cfg_result,
    #                                                                                  min_offset))
    #     self.vga_base = vga_base_result
    #     self._b.mdio_write(0xD44B, vga_cfg_result)
    #     if save_cfg:
    #         self._b.store_other_cfg_regs_to_exflash()
    #         time.sleep(1)
    #         print("Update config tab[sheet: {}] successfully".format(self._b.get_current_dsp_mode()))
    #     return vga_list[vga_cali_idx]

    def search_best_vga(self, demod_tar=1000, tar_offset=300, vga_start=1*8, vga_end=6*8,vga_type=0,vga_step=1*8, bias_offset=0.05, cycle=10, en_print=False, select_min=False):
        '''

        :param demod_tar:
        :param tar_offset:
        :param vga_start:
        :param vga_end:
        :param vga_type:  0, child 1:parent
        :param vga_step:
        :param bias_offset:
        :param cycle:
        :param en_print:
        :param select_min:
        :return:
        '''
        print("[{}] cali, select_min={}".format(["child","parent"][vga_type], select_min))
        min_offset = 0
        cali_converged = False
        vga_range_low = 0
        vga_range_high = 0
        ret = {}
        vga_cali = 1 * 8
        DemodCalcFactorAdj =False
        DemodCalcFactor_ratio = 1.0
        vga_range_len = int((vga_end - vga_start) / vga_step) + 1
        idx = 0
        for vga_idx in range(vga_range_len):
            if 0 == vga_start and 0 == vga_idx:  # vga != 0
                continue
            vga_gain_base_set = vga_start + vga_idx * vga_step
            ret_demod = self.test_demod_under_offset_and_vga_gain_base(vga_gain_base_set=vga_gain_base_set,
                                                                       vga_type=vga_type,
                                                                       bias_offset=bias_offset,
                                                                       cycle=cycle,
                                                                       en_print=en_print)

            print("parent_mean_demod={:.1f}, child_mean demod={:.1f}".format(ret_demod['parent_mean'], ret_demod['child_mean']))

            real_demod = ret_demod['child_mean'] if 0==vga_type else ret_demod['parent_mean']

            offset = abs(int(real_demod) - demod_tar)
            # search the vga with min offset
            if 0 == idx:
                min_offset = offset
                vga_cali = vga_gain_base_set
            else:
                if offset < min_offset:
                    min_offset = offset
                    vga_cali = vga_gain_base_set

            if offset <= tar_offset:  # demod in the range, cali converged
                vga_cali = vga_gain_base_set
                cali_converged = True
                break

            if select_min: # force to select the vga with min demod offset
                if real_demod > (demod_tar + tar_offset):  # break if already exceed demod range
                    if vga_gain_base_set == vga_step and (real_demod - demod_tar) > 3* tar_offset: # min vga still far away from range
                        DemodCalcFactorAdj =True
                        DemodCalcFactor_ratio = demod_tar / real_demod
                    break
            else: # search the vga range if not force select the vga with min demod offset
                if real_demod > (demod_tar + tar_offset): # break if already exceed demod range
                    if 0 == idx:    # init vga range if first vga already exceed demod range
                        vga_range_low = 0 * vga_step
                        vga_range_high = vga_gain_base_set
                    break

                if real_demod <= (demod_tar - tar_offset):  # refresh vga range only if demod below demod range
                    vga_range_low = vga_gain_base_set
                    vga_range_high = vga_gain_base_set + vga_step
                    if (vga_range_len - 1) == vga_idx:  # select last vga val if still below demod range
                        if abs(real_demod - demod_tar) > 3 * tar_offset:  # max vga still far away from range
                            DemodCalcFactorAdj = True
                            DemodCalcFactor_ratio = demod_tar / real_demod
                        vga_cali = vga_gain_base_set
                        cali_converged = True
                        break
            idx += 1

        if select_min or cali_converged:
            ret["min_offset"] = min_offset
            ret["vga_cali"] = vga_cali
            ret["cali_converged"] = True
            ret["DemodCalcFactorAdj"] = DemodCalcFactorAdj
            ret["DemodCalcFactor_ratio"] = DemodCalcFactor_ratio
            print(ret)
            return ret
        ret["cali_converged"] = False
        ret["vga_range_low"] = vga_range_low
        ret["vga_range_high"] = vga_range_high
        print(ret)
        return ret


    def calib_vga_gain_base(self,demod_tar=1000, tar_offset=300, vga_type=0, bias_offset=0.05, cycle=10, en_print=False, save_cfg=False,en_check=False):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_gain_base:
            print("unsupported")
            return
        if not self.wait_ready():
            if not self.force_relock(): # try relock at vga_base==1
                return
        vga_debug_gain_val = self.vga_debug_gain

        if 0 == vga_type: # child
            print("[child] calib, origin vga_gain_base = {}, vga_cfg_child = {}".format(
                    self.vga_gain_base,
                    self._b.mdio_read(0xd44b),
                    ))
            vga_start_coarse = 1 * vga_debug_gain_val
            vga_end_coarse = (0xff//vga_debug_gain_val) * vga_debug_gain_val # (0xff//vga_debug_gain_val) * vga_debug_gain_val
            vga_step_coarse = vga_debug_gain_val
            vga_step_fine = 1
        else:   # parent
            print("[parent] calib, origin vga_gain_base_parent = {}, vga_cfg_parent = {}".format(
                    self.vga_gain_base_parent,
                    self._b.mdio_read(0xd52d)
                    ))
            vga_start_coarse = 1 * vga_debug_gain_val * self.VGA_RATIO
            vga_end_coarse = (0xff//(vga_debug_gain_val* self.VGA_RATIO)) * (vga_debug_gain_val* self.VGA_RATIO) # (0xff//(vga_debug_gain_val* self.VGA_RATIO)) * (vga_debug_gain_val* self.VGA_RATIO)
            vga_step_coarse = vga_debug_gain_val * self.VGA_RATIO

            vga_step_fine = self.VGA_RATIO

        vga_gain_base_result = 0
        min_offset = 0
        vga_cfg_result = 0
        demodFactor_result = 0.0

        # Coarse calibraion
        ret1 = self.search_best_vga(demod_tar=demod_tar,
                                   tar_offset=tar_offset,
                                   vga_start=vga_start_coarse,
                                   vga_end=vga_end_coarse,
                                   vga_type=vga_type,
                                   vga_step=vga_step_coarse,
                                   bias_offset=bias_offset,
                                   cycle=cycle,
                                   en_print=en_print,
                                   select_min=False)
        if ret1["cali_converged"]:
            vga_gain_base_result = ret1["vga_cali"]
            min_offset = ret1["min_offset"]
            DemodCalcFactorAdj = ret1["DemodCalcFactorAdj"]
            DemodCalcFactor_ratio = ret1["DemodCalcFactor_ratio"]
        else:
            # Fine calibraion
            ret2 = self.search_best_vga(demod_tar=demod_tar,
                                        tar_offset=tar_offset,
                                        vga_start=ret1["vga_range_low"],
                                        vga_end=ret1["vga_range_high"],
                                        vga_type=vga_type,
                                        vga_step=vga_step_fine,
                                        bias_offset=bias_offset,
                                        cycle=cycle,
                                        en_print=en_print,
                                        select_min=True)
            vga_gain_base_result = ret2["vga_cali"]
            min_offset = ret2["min_offset"]
            DemodCalcFactorAdj = ret2["DemodCalcFactorAdj"]
            DemodCalcFactor_ratio = ret2["DemodCalcFactor_ratio"]

        # check or not?
        if en_check:
            demodFactor_result = DemodCalcFactor_ratio * self.demodCalcFactor_child if 0 ==vga_type else DemodCalcFactor_ratio * self.demodCalcFactor_parent
            check_ret = self.test_demod_under_offset_and_vga_gain_base(vga_gain_base_set=vga_gain_base_result,
                                                                   vga_type=vga_type,
                                                                   bias_offset=bias_offset,
                                                                   cycle=cycle,
                                                                   en_print=en_print,
                                                                   demodFactor=demodFactor_result,
                                                                   en_demodfactor= DemodCalcFactorAdj)
            print("check result: parent_mean_demod={:.1f}, child_mean demod={:.1f}".format(check_ret['parent_mean'],
                                                                                           check_ret['child_mean'],))
            check_demod = check_ret['child_mean'] if 0 == vga_type else check_ret['parent_mean']
            check_offset = 2*tar_offset if 0 == vga_type else 4*tar_offset # parent has bigger demod ripple
            if abs(check_demod - demod_tar) <= check_offset:
                print('check passed')
            else:
                print("check failed, demod out of range, please retry")
                from .flash import Flash
                f = Flash(self._b)
                f.record_vga_calib_log(0, vga_type, self._b.mdio_read(0x900b) & 0xff)
                time.sleep(1)
                return

        if 0 == vga_type:  # child
            vga_cfg_result = int(vga_gain_base_result / vga_debug_gain_val * 100000.0 / 0xff) + 1
            # print("[child] cali result: vga_gain_base = {}, vga_cfg = {}, demod offset={:.1f}".format(vga_gain_base_result,
            #                                                                              vga_cfg_result,
            #                                                                              min_offset))
            self.vga_gain_base = vga_gain_base_result
            self._b.mdio_write(0xD44B, vga_cfg_result)
            if self.support_demodCalcFactor and DemodCalcFactorAdj:
                self.demodCalcFactor_child = DemodCalcFactor_ratio * self.demodCalcFactor_child
                self._b.mdio_write_float_cfg(0xd52e, self.demodCalcFactor_child)
            print("[child] cali result: vga_gain_base = {}, vga_cfg = {}, demod offset={:.1f}, "
                  "DemodCalcFactorAdj={}, demodCalcFactor_child={:.1f}".format(  vga_gain_base_result,
                                                                                vga_cfg_result,
                                                                                min_offset,
                                                                                DemodCalcFactorAdj,
                                                                                self.demodCalcFactor_child,
                                                                                ))
        else: #parent
            vga_cfg_result = int(vga_gain_base_result / (self.VGA_RATIO*vga_debug_gain_val) * 100000.0 / 0xff) + 1
            # print("[parent] cali result: vga_gain_base_parent = {}, vga_cfg_parent = {}, demod offset={:.1f}".format(vga_gain_base_result,
            #                                                                              vga_cfg_result,
            #                                                                              min_offset))
            self.vga_gain_base_parent = vga_gain_base_result
            self._b.mdio_write(0xD52D, vga_cfg_result)
            if self.support_demodCalcFactor and DemodCalcFactorAdj:
                self.demodCalcFactor_parent = DemodCalcFactor_ratio * self.demodCalcFactor_parent
                self._b.mdio_write_float_cfg(0xd530, self.demodCalcFactor_parent)
            print("[parent] cali result: vga_gain_base_parent = {}, vga_cfg = {}, demod offset={:.1f}, "
                  "DemodCalcFactorAdj={}, demodCalcFactor_parent={:.1f}".format(  vga_gain_base_result,
                                                                                vga_cfg_result,
                                                                                min_offset,
                                                                                DemodCalcFactorAdj,
                                                                                self.demodCalcFactor_parent,
                                                                                ))

        if save_cfg:
            self._b.store_other_cfg_regs_to_exflash()
            time.sleep(1)
            from .flash import Flash
            f = Flash(self._b)
            f.record_vga_calib_log(1, vga_type, self._b.mdio_read(0x900b) & 0xff)
            time.sleep(1)
            print("Update config tab[sheet: {}] successfully".format(self._b.get_current_dsp_mode()))
        return vga_gain_base_result

    def calib_vga(self, en_print=False, save_cfg=True):
        self.calib_vga_gain_base(demod_tar=1100, tar_offset=int(1100*0.1), vga_type=0, bias_offset=0.05, cycle=10,
                                 en_print=en_print, save_cfg=save_cfg, en_check=True)
        self.calib_vga_gain_base(demod_tar=70, tar_offset=int(70*0.1), vga_type=1, bias_offset=0.05, cycle=30,
                                 en_print=en_print, save_cfg=save_cfg, en_check=True)

    def calib_theta(self, theta, csv_path, ref_len=ABC_LCM_LEN, p_div=ABC_P_DIV, i_div=ABC_I_DIV, method=Theta_Method):
        # if not self.support_debug:
        #     print("not support")
        #     return
        demod_adc_raw, demod_adc_filter_origin, phase, demod_sin_fw, demod_cos_fw = self.read_demod_tab(csv_path)
        demod_filter_aver = [0] * ref_len      # select average data to cali
        for i in range(ref_len *3, ref_len *9): #discard 0,1,2, and 9
            demod_filter_aver[i%ref_len] += demod_adc_filter_origin[i]

        for i in range(ref_len):
            demod_filter_aver[i] /= 6

        import math
        #gen sin reference wave
        sin_wave = [0.0] * ref_len
        cos_wave = [0.0] * ref_len
        PI = 3.1415926
        if phase in [0,3]:
            fDivlen = p_div
        else:
            fDivlen = i_div
        usDatalen = ref_len
        amp = 1.0
        if 0 == method: # used in acfp2 dma
            for i in range(1, usDatalen + 1):
                sin_wave[i - 1] = math.sin(2 * PI * i / fDivlen + PI * theta / 180.0) * amp
                cos_wave[i - 1] = math.cos(2 * PI * i / fDivlen + PI * theta / 180.0) * amp
        else:       # used in gpt
            for i in range(0, usDatalen):
                sin_wave[i] = math.sin(2 * PI * i / fDivlen + PI * theta / 180.0) * amp
                cos_wave[i] = math.cos(2 * PI * i / fDivlen + PI * theta / 180.0) * amp
        import matplotlib.pyplot as plt

        fig = plt.figure(figsize=(10, 6))
        ax1 = fig.add_subplot(111)
        ax1.plot(demod_filter_aver, label='demod_filter')
        ax1.set_ylabel('Demod')
        ax2 = ax1.twinx()
        ax2.plot(sin_wave, 'r', label='sin_refer')
        ax2.set_ylabel('sin_refer')
        ax1.legend(loc='upper left')
        ax2.legend(loc='upper right')
        fig.savefig(csv_path.replace('.csv', '_theta_{}.png'.format(theta)), bbox_inches='tight', pad_inches=0, dpi=350)

        plt.close()
        return demod_filter_aver, sin_wave

    def get_bias_default_cfg(self):
        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        bias_reg_list = [0xd452, 0xd44e, 0xd450, 0xd458, 0xd454, 0xd456]
        for ph in range(6):
            self._bias_default_cfg[ph] = self._b.mdio_read_float_cfg(bias_reg_list[ph])

    def reinit_all_default_bias(self):
        self.get_bias_default_cfg()
        for ph in range(6):
            self._bias_aout[ph].aval = self._bias_default_cfg[ph]

    def force_relock(self,vga_gain_base=1,vga_gain_base_parent=5):
        if not self._initialized:
            self.initialize()
        if not self.support_vga_gain_base:
            self.vga_base = vga_gain_base
        else:
            self.vga_gain_base = vga_gain_base
            self.vga_gain_base_parent = vga_gain_base_parent

        self.reinit_all_default_bias()
        if self.wait_ready():
            print("lock succeed, with vga_gain_base={}".format(vga_gain_base))
            return True
        else:
            print("failed to lock")
            return False

    def calib_vga_via_reg(self, child_demod_tar_50mv=1100, child_tar_offset_50mv=110, parent_demod_tar_50mv=70, parent_tar_offset_50mv=7, save_cfg=False):
        from .version import Version
        ver = Version(self._b)
        if ver.active_fw_version() < 0x01011306:
            print("unsupported")
            return

        if not self._b.is_vendor_verified():
            self._b.enter_vendor_password()
        print("[child] origin vga_gain_base = {}, vga_cfg = {}, 50mv_demod target: {}, offset: {}".format(
            self.vga_gain_base, self._b.mdio_read(0xd44b), child_demod_tar_50mv, child_tar_offset_50mv))
        print("[parent] origin vga_gain_base_parent = {}, vga_cfg_parent = {}, 50mv_demod target: {}, offset: {}".format(
            self.vga_gain_base_parent, self._b.mdio_read(0xD52D), parent_demod_tar_50mv, parent_tar_offset_50mv))
        self._b.mdio_write(0xd81c, child_demod_tar_50mv)
        self._b.mdio_write(0xd81d, child_tar_offset_50mv)
        self._b.mdio_write(0xd81f, parent_demod_tar_50mv)
        self._b.mdio_write(0xd820, parent_tar_offset_50mv)
        time_start = time.time()
        self._b.mdio_write_bit(0x900a, 4, 1)
        time.sleep(1)
        time_tick=0
        while not self._b.mdio_write_is_ready():
            print("\rcali in process" + '.'* (time_tick%4), end='   ',flush=True)
            time_tick +=1
            time.sleep(1)
        print()
        if self._b.mdio_read(0xd81e) == 0xeeee or self._b.mdio_read(0xd821) == 0xeeee:
            print("failed to cali, code[0xeeee]: ABC unlock")
            return
        if self._b.mdio_read(0xd81e) == 0xefef or self._b.mdio_read(0xd821) == 0xefef:
            print("failed to cali, code[0xefef]: check failed")
            return
        if save_cfg:
            self._b.store_other_cfg_regs_to_exflash()
            time.sleep(1)
            print("Update config tab[sheet: {}] successfully".format(self._b.get_current_dsp_mode()))

        print("mode={}, cali result:\n"
              "[child] vga_gain_base={}, \tvga_cfg = {}, \tmin_demod_offset={}\n"
              "[parent] vga_gain_base_parent={}, \tvga_cfg_parent = {}, \tmin_demod_offset={} \n"
              "time used:{:.1f}".format(
            self._b.get_current_dsp_mode(),
            self.vga_gain_base,
            self._b.mdio_read(0xd44b),
            self._b.mdio_read(0xd81e),
            self.vga_gain_base_parent,
            self._b.mdio_read(0xd52d),
            self._b.mdio_read(0xd821),
            time.time() - time_start))

    def test_demod_sensitivity(self,bias_offset=0.002,cycle=10,aver_times=10,en_print=False):
        vga_gain_base_origin = self.vga_gain_base
        demod_min_list =[0.0]*8
        demod_max_list = [0.0] * 8
        demod_sum = [0.0] * 8
        key_list = self.phase_name
        key_list.append('parent_mean')
        key_list.append('child_mean')

        for idx in range(cycle):
            print("cycle {}".format(idx))
            demod = self.test_demod_under_offset_and_vga_gain_base(vga_gain_base_origin,0,
                                                                   bias_offset,
                                                                   cycle=aver_times,
                                                                   en_print=en_print)
            print(demod)
            for ph in range(8):
                if ph < 6:
                    demod_val = demod['all'][ph]
                elif ph == 6:
                    demod_val = demod['parent_mean']
                else:
                    demod_val = demod['child_mean']
                if 0 == idx:
                    demod_min_list[ph] = demod_val
                    demod_max_list[ph] = demod_val
                else:
                    if demod_val < demod_min_list[ph]:
                        demod_min_list[ph] = demod_val
                    if demod_val > demod_max_list[ph]:
                        demod_max_list[ph] = demod_val
                demod_sum[ph] += demod_val

        for idx in range(len(demod_sum)):
            demod_sum[idx] /=cycle

        ret_all = {}
        for idx in range(len(demod_sum)):
            ret = {}
            ret['min'] = demod_min_list[idx]
            ret['max'] = demod_max_list[idx]
            ret['mean'] = demod_sum[idx]
            ret['ripple'] = (ret['max'] - ret['min'])/abs(ret['mean'])
            ret_all[key_list[idx]] = ret

        return ret_all

    def demod_sensitivity_log(self, vgaDebugGainList=None, biasoffsetlist=None, log_dir=None):
        from .version import Version
        if log_dir is None:
            log_dir = "../TestLog/DemodSensitivity"
        run_ver = Version(self._b)
        if not (os.path.exists(log_dir)):
            os.makedirs(log_dir)
        log_file = open(os.path.join(log_dir, "SN({})_FW({})_{}.csv".format(self._b.get_module_sn(),
                                                                             hex(run_ver.active_fw_version()),
                                                                             time.strftime("%Y%m%d%H%M%S"))), 'w')
        log_file.write(
            'vga_child, vga_parent, bias_offset,phase, min_demod, max_demod, mean, ripple\n')
        if vgaDebugGainList is None:
            vgaDebugGainList =[8,16,20]
        if biasoffsetlist is None:
            biasoffsetlist=[0.002, 0.003, 0.004]
        # demodCalcFactorDict= {8:160,16:172,20:176}

        for vga_gain in vgaDebugGainList:
            # self.demodCalcFactor = demodCalcFactorDict[vga_gain]
            self.vga_debug_gain = vga_gain
            vga_parent = self.vga_gain_base_parent
            vga_child = self.vga_gain_base
            time.sleep(5) # wait bias stable
            for bias_offset in biasoffsetlist:
                ret = self.test_demod_sensitivity(bias_offset)
                for phase, info in ret.items():

                    line = "{},{},{},{},{},{},{},{}\n".format(vga_child,
                                                         vga_parent,
                                                         bias_offset,
                                                         phase,
                                                         info['min'],
                                                         info['max'],
                                                         info['mean'],
                                                         info['ripple'],)
                    print(line)
                    log_file.write(line)
                    log_file.flush()
        log_file.close()

    def mpd_resp(self):
        from .apc import APC
        from .aout import Aout
        from .ain import Ain
        from .ddm import DDM
        apc = APC(self._b)
        ddm = DDM(self._b)
        apc.service = 0
        txvoa = Aout(self._b, 'TX_VOA_DAC')
        mpd_dc = Ain(self._b, 'MZ_MPD_DC_ADC')
        origin_val = txvoa.aval
        txvoa.aval = 0
        time.sleep(2)
        # cdmtxpower_mw = 10 **(ddm.tx_power/10)
        # cdm_current_ua = mpd_dc.aval/20*1e3
        resp = mpd_dc.aval/20*1e3/(10 **(ddm.tx_power/10)) # cdm_current_ua/cdmtxpower_mw
        # resp = cdm_current_ua/cdmtxpower_mw  # cdm_current_ua/cdmtxpower_mw
        txvoa.aval = origin_val
        apc.service = 1

        return resp   
