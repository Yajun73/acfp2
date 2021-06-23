from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout

import time
import struct

CMD_CODE_CFG = 0x0e06

idx_txK = 86
idx_txB = 90
idx_rxK = 94
idx_rxB = 98
idx_vccK = 102
idx_vccB = 106
idx_x6Param = 130 
idx_x5Param = 135 
idx_x4Param = 140 
idx_x3Param = 145 
idx_x2Param = 150
idx_x1Param = 155 
idx_x0Param = 160 
idx_rxLosSrc = 200
idx_dsp_use_channel_1 = 260
idx_dsp_use_channel_2 = 261
idx_dsp_mode = 262

class Config:
    def __init__(self, broker):
        self._b = broker

    def get_int(self, idx):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, idx)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_CFG)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def set_int(self, idx, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, idx)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, CMD_CODE_CFG)
        while self._b.ddb_cip():
            pass

    def get_float(self, idx):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, idx)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_CFG)
        while self._b.ddb_cip():
            pass
        val1 = self._b.mdio_read(0x9c02)
        val2 = self._b.mdio_read(0x9c03)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        target = struct.unpack('<1f', b)[0]
        return target

    def set_float(self, idx, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, idx)
        vs = struct.pack('<1f', val)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, CMD_CODE_CFG)
        while self._b.ddb_cip():
            pass

    @property
    def dsp_use_channel_1(self):
        return self.get_int(idx_dsp_use_channel_1)
    
    @dsp_use_channel_1.setter
    def dsp_use_channel_1(self, value):
        self.set_int(idx_dsp_use_channel_1, value)
        
    @property
    def dsp_use_channel_2(self):
        return self.get_int(idx_dsp_use_channel_2)
    
    @dsp_use_channel_2.setter
    def dsp_use_channel_2(self, value):
        self.set_int(idx_dsp_use_channel_2, value)        
        
    @property
    def dsp_mode(self):
        return self.get_int(idx_dsp_mode)
    
    @dsp_mode.setter
    def dsp_mode(self, value):
        self.set_int(idx_dsp_mode, value)                