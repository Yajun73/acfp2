from .broker import Broker
import struct

class Ain:
    IDS = '''
        TX_MPD_DC_ADC
        TX_MPD_AC_ADC
        DRV_4V_ADC
        ICR_3V3_ADC
        SOA_CURR_ADC
        SOA_VOL_ADC
        HW_VER_ADC
        RX_MPD_ADC
        PI_XI
        PI_YI
        PI_XQ
        PI_YQ
        CASE_THM_ADC
        PCB_TEMP_ADC
        MOD_THERM_ADC
        MCU1INTERNAL_TEMP_SNS
        MCU1INTERNAL_AVDD
        MCU1INTERNAL_IOVDD0
        MCU1INTERNAL_IOVDD1
        GA_XI
        GA_XQ
        GA_YI
        GA_YQ

        ITEC
        VTEC
        IN_3V3_ADC

        MZ_MPD_DC_ADC
        DSP_VDD18_ADC
        MZ_MPD_AC_ADC
        DSP_VDDM_ADC
        MCU_3V3_ADC
        PWR_15V_ADC
        DSP_VDD_ADC
        PVIN_TEC_ADC
        DSP_VDDA12_ADC
        DRV_3V3_ADC
        N2V5_ADC
        SOA_PW_ADC
        DSP_VDDA_ADC
        RX_5V_ADC
        TX_5V_ADC
        REF_A_3V_ADC
        MCU2INTERNAL_TEMP_SNS
        MCU2INTERNAL_AVDD
        MCU2INTERNAL_IOVDD0
        MCU2INTERNAL_IOVDD1
    '''.split()

    def __init__(self, broker, id):
        self._b = broker
        self._id = self.IDS.index(id)
        
    def __str__(self):
        return str({self.IDS[self._id]: self.val})

    @property
    def id(self):
        return self.IDS[self._id]
        
    @property
    def dval(self):
        dval, aval = self.val
        return dval

    @property
    def aval(self):
        dval, aval = self.val
        return aval

    @property
    def val(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, self._id)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f04)
        while self._b.ddb_cip():
            pass
        if 4 == self._b.mdio_read(0x9c01) and self._id == self._b.mdio_read(0x9c02):            
            _dval = self._b.mdio_read(0x9c03)
            val1 = self._b.mdio_read(0x9c04)
            # print(hex(val1))
            val2 = self._b.mdio_read(0x9c05)
            # print(hex(val2))
            b = bytearray()
            b.append(val1 & 0xff)
            b.append(val1 >> 8)
            b.append(val2 & 0xff)
            b.append(val2 >> 8)
            # print(''.join(format(bs, '02x') for bs in b))
            _aval = struct.unpack('<1f', b)[0]
            return (_dval, _aval)
        else:
            return (0, 0.0)

    def avg_val(self, count):
        sum_dval = 0
        sum_aval = 0
        for i in range(count):
             dval, aval = self.val
             sum_dval += dval
             sum_aval += aval
        return (sum_dval / count, sum_aval / count)     

    def avg_aval(self, count):
        dval, aval = self.avg_val(count)
        return aval

    def avg_dval(self, count):
        dval, aval = self.avg_val(count)
        return dval
