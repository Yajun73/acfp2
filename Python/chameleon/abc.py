from .broker import Broker
import struct
import math 

class ABC:
    def __init__(self, broker):
        self._b = broker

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

        val1 = self._b.mdio_read(0x9c02)
        val2 = self._b.mdio_read(0x9c03)
        b = bytearray()
        b.append(val1 & 0xff)
        b.append(val1 >> 8)
        b.append(val2 & 0xff)
        b.append(val2 >> 8)
        return struct.unpack('<1f', b)[0] 

    def dma_demod_table(self, ph):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x16)
        self._b.mdio_write(0x9c03, ph)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f08)
        while self._b.ddb_cip():
            pass

        data = []
        length = self._b.mdio_read(0x9c01)
        for i in range(length):
            val1 = self._b.mdio_read(0x9c02 + i)            
            data.append(val1)        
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


