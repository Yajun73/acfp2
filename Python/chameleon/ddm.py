from .broker import Broker
from .ain import Ain

import ctypes
import math

class DDM:
    def __init__(self, broker):
        self._b = broker

    @property
    def tx_power(self):
        val = self._b.mdio_read(0xb4a0)
        return ctypes.c_int16(val).value / 100.0

    @property
    def rx_power(self):
        val = self._b.mdio_read(0xb4e0)
        return ctypes.c_int16(val).value / 100.0

    @property
    def tx_power_target(self):
        val = self._b.mdio_read(0xb410)
        return ctypes.c_int16(val).value / 100.0

    @tx_power_target.setter
    def tx_power_target(self, val):
        val = val * 100
        self._b.mdio_write(0xb410, int(val))

    @tx_power.setter
    def tx_power(self, val):
        self.tx_power_target = val

    @property
    def siop(self):
        val = self._b.mdio_read(0xb5cf) # read 0xb5ce if FW < V0.2.d.2a
        return ctypes.c_int16(val).value / 100.0

    @property
    def vcc(self):
        val = self._b.mdio_read(0xb030)
        return ctypes.c_int16(val).value / 1000.0

    @property
    def case_temp(self):
        val = self._b.mdio_read(0xb02f)
        return ctypes.c_int16(val).value / 256.0

    @property
    def laser_temperature(self):
        val = self._b.mdio_read(0xB340)
        return ctypes.c_int16(val).value / 256.0

    @property
    def laser_tec_temperature(self):
        val = self._b.mdio_read(0xB340)
        return ctypes.c_int16(val).value / 256.0

    @property
    def laser_case_temperature(self):
        val = self._b.mdio_read(0x904a)
        return ctypes.c_int16(val).value / 256.0

    @property
    def dsp_temperatures(self):
        return [self._b.mdio_read(0x904b)/256, self._b.mdio_read(0x904c)/256, self._b.mdio_read(0x904d)/256, self._b.mdio_read(0x904e)/256]

    @property
    def dsp_avg_temp(self):
        ret='{:016b}'.format(self._b.mdio_read(0xb5e0))
        val_h = ret[0:8]
        val_l = ret[8:16]
        val_l_sum = 0
        idx = [-8, -7, -6, -5, -4, -3, -2, -1]
        for i in range(0,8):
            val_l_sum += 2 ** idx[i] * int(val_l[i])
        
        return round( (int(val_h,2) + val_l_sum), 2)

    def get_tx_power_adc(self, txK, txB):
        txpwr_pin = Ain(self._b, 'TX_MPD_DC_ADC')
        return txK * txpwr_pin.dval + txB

    def get_rx_power_adc(self, rxK, rxB):
        rxpwr_pin = Ain(self._b, 'RX_MPD_ADC')
        return rxK * rxpwr_pin.dval + rxB

    def getDDMCaseTemperature_adc(self, tempK, tempB):
        case_temp = Ain(self._b, 'CASE_THM_ADC')
        state = self._b.mdio_read(0xb016)
        if state == 0x8 or state == 0x10 or state == 0x20 or state == 0x80:
            floatValue = tempK * case_temp.aval + tempB
        else:
            floatValue = 1.0 * case_temp.aval + 0.0        
        return floatValue

    @property
    def ber(self):
        return self._b.mdio_read_float(0x9050 ,1)

    @property
    def osnr(self):
        return self._b.mdio_read(0xBA00)/10