from .broker import Broker
import struct

class Aout2:
    IDS = '''
        TX_VOA_DAC
        DRV_4V_DAC
        TEC_DAC

        OA_XI
        OA_XQ
        OA_YI
        OA_YQ

        SOA_DAC
        RX_VOA_DAC

        TRACE_R

        RX_LOS_TH_DAC
        MOD_VBX_DAC
        MOD_VBY_DAC
        PH_XI_AC_DAC
        PH_XQ_AC_DAC
        PH_YI_AC_DAC
        PH_YQ_AC_DAC
        PH_XP_AC_DAC
        PH_YP_AC_DAC
        SOA_PW_DAC

        PH_XI_DAC
        PH_XQ_DAC
        PH_XP_DAC
        PH_YI_DAC
        PH_YQ_DAC
        PH_YP_DAC
        EQ_XP_DAC
        EQ_YP_DAC

        ABC_VGA_R
    '''.split()

    def __init__(self, broker, id):
        self._b = broker
        self._id = self.IDS.index(id)

        
    def __str__(self):
        return str({self.IDS[self._id]: self.val})

    # @property
    def id(self):
        return self.IDS[self._id]

    # @property
    def dval_get(self):
        dval, aval = self.val()
        return dval

    # @property
    def aval_get(self):
        dval, aval = self.val()
        return aval

    # @property
    def val(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f05)
        while self._b.ddb_cip():
            pass
        if 4 == self._b.mdio_read(0x9c01) and self._id == self._b.mdio_read(0x9c02):            
            _dval = self._b.mdio_read(0x9c03)
            # val1 = self._b.mdio_read(0x9c04)
            # val2 = self._b.mdio_read(0x9c05)
            # b = bytearray()
            # b.append(val1 & 0xff)
            # b.append(val1 >> 8)
            # b.append(val2 & 0xff)
            # b.append(val2 >> 8)
            # _aval = struct.unpack('<1f', b)[0]
            _aval = self._b.mdio_read_float(0x9c04, Broker.LITTLE_ENDIAN)
            return (_dval, _aval)
        else:
            return (0, 0.0)

    # @aval.setter
    def aval_sett(self, v):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        vs = struct.pack('<1f', v)
        self._b.mdio_write(0x9c03, (vs[1] << 8) | vs[0])
        self._b.mdio_write(0x9c04, (vs[3] << 8) | vs[2])
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f05)
        while self._b.ddb_cip():
            pass

    # @dval.setter
    def dval_sett(self, v):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        self._b.mdio_write(0x9c03, v)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f05)
        while self._b.ddb_cip():
            pass
