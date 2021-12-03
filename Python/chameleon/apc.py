from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout

import time
import struct

CMD_CODE_APC = 0x0e04

class APC:
    def __init__(self, broker):
        self._b = broker
        self.soa = APC_SOA(self._b)

    @property
    def service(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @service.setter
    def service(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def target(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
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

    @target.setter
    def target(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        vs = struct.pack('<1f', val)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def pid(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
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

    @pid.setter
    def pid(self, vals):
        p, i, d, i_min, i_max = vals
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)

        vs = struct.pack('<1f', p)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i)
        self._b.mdio_write(0x9c05, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c06, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', d)
        self._b.mdio_write(0x9c07, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c08, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_min)
        self._b.mdio_write(0x9c09, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0a, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_max)
        self._b.mdio_write(0x9c0b, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0c, (vs[3] << 8) | vs[2])

        self._b.mdio_write(0x9c01, 11)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def period(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @period.setter
    def period(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def stage(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x07)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @stage.setter
    def stage(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x07)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass


class APC_SOA:
    def __init__(self, broker):
        self._b = broker

    @property
    def service(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @service.setter
    def service(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c03, val)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def target(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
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

    @target.setter
    def target(self, val):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x09)
        vs = struct.pack('<1f', val)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass

    @property
    def pid(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0a)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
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

    @pid.setter
    def pid(self, vals):
        p, i, d, i_min, i_max = vals
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x0a)

        vs = struct.pack('<1f', p)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i)
        self._b.mdio_write(0x9c05, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c06, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', d)
        self._b.mdio_write(0x9c07, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c08, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_min)
        self._b.mdio_write(0x9c09, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0a, (vs[3] << 8) | vs[2])

        vs = struct.pack('<1f', i_max)
        self._b.mdio_write(0x9c0b, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c0c, (vs[3] << 8) | vs[2])

        self._b.mdio_write(0x9c01, 11)
        self._b.mdio_write(0x9c00, CMD_CODE_APC)
        while self._b.ddb_cip():
            pass


