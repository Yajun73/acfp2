from .broker import Broker
from .ain import Ain

import ctypes
import math

class DDM:
    RXPOWER_1_ORDER_CALIB = 0
    RXPOWER_4_ORDER_CALIB = 1
    def __init__(self, broker):
        self._b = broker
        self._rxpower_calib_type = DDM.RXPOWER_1_ORDER_CALIB  # 0: 1_order, 1:4_order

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

    @property
    def tx_power_raw(self):
        val = self._b.mdio_read(0x922b)
        return ctypes.c_int16(val).value / 100.0

    def tx_power_c(self,offset_chan_list=None,offset_temp_list=None, temp_list=None, chan_list=None):
        tx_power_raw = self.tx_power
        if int(tx_power_raw) == -40:
            return -40.0

        if temp_list is None:
            temp_list = [22, 46.8, 72]  # case_temp reference
        if chan_list is None:
            chan_list = [1, 369, 777]  # channel reference
        if offset_chan_list is None:
            offset_chan_list = [-0.213,-0.138,-0.088]  # chan 1, 369, 777 in temp_list[1], realpower - ddm

        if offset_temp_list is None:
            offset_temp_list = [-0.282, -0.138, -0.039]  # temp 5(22.5), 30(47.4), 55(72) in chan_369, realpower - ddm
        offset_temp_mid = offset_temp_list[1]
        for i in range(len(offset_temp_list)):
            offset_temp_list[i] -= offset_temp_mid # offset with temp_list[1]
        
        msa_chan = self._b.mdio_read(0xb400) &0x3ff
        temp = self.case_temp
        offset_chan_compen = linear(chan_list,offset_chan_list, msa_chan)
        # print("chan={}, offset_chan_compen={}".format(msa_chan, offset_chan_compen))
        offset_temp_compen = linear(temp_list, offset_temp_list, temp)
        # print("temp={}, offset_temp_compen={}".format(temp,offset_temp_compen))
        offset_total_compen = offset_temp_compen + offset_chan_compen
        return tx_power_raw + offset_total_compen

    def rx_power_c_poly(self, th_low, th_high, coeff_1=None, coeff_4=None):
        if coeff_4 is None:
            # coeff_4 = [-249.75, 970.96, -1630.0, 1273.0, -369.79] # A0522600007
            coeff_4 = [-111.34, 289.23, -392.92, 286.22, -77.925]  # A0422600089
        if coeff_1 is None:
            coeff_1 = [-57.5537737424897, 0.00194047259158609]  # A0422600089
        rx_adc = Ain(self._b, "RX_MPD_ADC")
        rx_adc_aval = rx_adc.aval
        rx_adc_dval = rx_adc.dval
        if DDM.RXPOWER_1_ORDER_CALIB == self._rxpower_calib_type:  # current is 1_order
            if rx_adc_aval < th_low:
                self._rxpower_calib_type = DDM.RXPOWER_4_ORDER_CALIB  # switch to 4_order
        else:  # current is 4_order
            if rx_adc_aval > th_high:
                self._rxpower_calib_type = DDM.RXPOWER_1_ORDER_CALIB  # switch to 1_order

        calc_rxPower1 = 0.0
        calc_rxPower4 = 0.0
        for idx, coef in enumerate(coeff_4):
            calc_rxPower4 += coef * (rx_adc_aval ** idx)
        for idx, coef in enumerate(coeff_1):
            calc_rxPower1 += coef * (rx_adc_dval ** idx)
        calc_rxPower = calc_rxPower1 if DDM.RXPOWER_1_ORDER_CALIB == self._rxpower_calib_type else calc_rxPower4
        return calc_rxPower, calc_rxPower1, calc_rxPower4

    def rx_power_c_leakpower(self, leakpowerlist=None, casetemplist=None, m=0):
        if leakpowerlist is None:
            leakpowerlist= [-35.0, -33.5, -33, -33.3]   # A0522600007
        if casetemplist is None:
            casetemplist = [-1.5, 17.0, 46.0, 65.0]     # A0522600007
        temp = self.case_temp
        rx_power_origin = self.rx_power
        leakpower = linear(casetemplist, leakpowerlist, temp)
        if rx_power_origin > leakpower:
            calc_rxPower = 10 * math.log10(10**(rx_power_origin/10) - 10**(leakpower/10))
        else:
            calc_rxPower = rx_power_origin
        if 0==m:
            return calc_rxPower
        else:
            return calc_rxPower, leakpower

    @property
    def pm_interval(self):
        return ((self._b.mdio_read(0xb00b) >> 4) & 0b111111) + 1 #bit 9~4

    @pm_interval.setter
    def pm_interval(self, val):
        if 1 > val:
            print("error: val must>=1")
            return
        self._b.mdio_write_bitx(0xb00b, 9, 4, val -1) # bit 9~4

def linear(x_ref, y_ref, x_input):
    if len(x_ref) != len(y_ref):
        print("error reference")
        return

    len_ref = len(x_ref)
    for i in range(len(x_ref) - 1):
        for j in range(i+1, len(x_ref)):
            if x_ref[i] == x_ref[j]:
                print("error reference")
                return
    if x_ref[0] > x_ref[1]:
        dir = 1 # dicrease
        if x_input < x_ref[-1]:
            output = y_ref[len_ref-1] + (y_ref[len_ref-1] - y_ref[len_ref-2]) * (x_input - x_ref[len_ref-1]) / (
                        x_ref[len_ref-1] - x_ref[len_ref-2])
        elif x_input > x_ref[0]:
            output = y_ref[0] + (y_ref[0] - y_ref[1]) * (x_input - x_ref[0]) / (
                        x_ref[0] - x_ref[1])
        else:
            for i in range(len_ref-1):
                if x_ref[i] >= x_input >= x_ref[i + 1]:
                    output = y_ref[i + 1] + (y_ref[i] - y_ref[i + 1]) * (x_input - x_ref[i + 1]) / (x_ref[i] - x_ref[i + 1])
                    break
    else:
        dir = 0 # increase
        if x_input > x_ref[-1]:
            output = y_ref[len_ref-1] + (y_ref[len_ref-1] - y_ref[len_ref-2]) * (x_input - x_ref[len_ref-1]) / (
                        x_ref[len_ref-1] - x_ref[len_ref-2])
        elif x_input < x_ref[0]:
            output = y_ref[0] + (y_ref[0] - y_ref[1]) * (x_input - x_ref[0]) / (
                        x_ref[0] - x_ref[1])
        else:
            for i in range(len_ref-1):
                if x_ref[i + 1] >= x_input >= x_ref[i]:
                    # print("output= {} + ({} - {}) * ({} - {}) / ({} - {})".format(y_ref[i],y_ref[i + 1],
                    #                                                               y_ref[i],x_input,x_ref[i],
                    #                                                               x_ref[i+1],x_ref[i]))
                    output = y_ref[i] + (y_ref[i + 1] - y_ref[i]) * (x_input - x_ref[i]) / (x_ref[i+1] - x_ref[i])
                    break
    return output


