from .broker import Broker
from .dpin import DPin
from .ain import Ain
from .aout import Aout
from .imc import IMC

import time
import struct


class TEC:
    def __init__(self, broker):
        self._b = broker

    @property
    def service(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x01)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0a)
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
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def target(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x02)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0a)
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
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def pid(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x03)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0a)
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
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def period(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x06)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0a)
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
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def outputs(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x07)
        self._b.mdio_write(0x9c01, 1)
        self._b.mdio_write(0x9c00, 0x0f0a)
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

        return (p, i, d)

MACOM_VENDORID = 0x4d41
INPHI_VENDORID = 0x21b8
NEOSEMI_VENDORID = 0x1506

class DriverSPI:
    def __init__(self, broker):
        self._b = broker
        self._imc = IMC(self._b)

    def tx(self, data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x01)
        for i in range(len(data)):
            self._b.mdio_write(0x9c04 + i, data[i])
        self._b.mdio_write(0x9c01, len(data) + 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    def rx(self, len):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x02)
        self._b.mdio_write(0x9c04, len)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        len = self._b.mdio_read(0x9c01)
        for i in range(len):
            data.append(self._b.mdio_read(0x9c02 + i))
        return data

    def trx(self, data):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x03)
        for i in range(len(data)):
            self._b.mdio_write(0x9c04 + i, data[i])
        self._b.mdio_write(0x9c01, len(data) + 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        data = bytearray()
        rxlen = self._b.mdio_read(0x9c01)
        for i in range(rxlen):
            data.append(self._b.mdio_read(0x9c02 + i))
        return data

    @property
    def config(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x04)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    @config.setter
    def config(self, c):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x04)
        self._b.mdio_write(0x9c04, c)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def status(self):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x04)
        self._b.mdio_write(0x9c03, 0x05)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def regr(self, addr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def regr_imc(self, addr):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c03, addr)
        self._b.mdio_write(0x9c01, 2)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass
        return self._b.mdio_read(0x9c02)

    def regw_imc(self, regv):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x08)
        self._b.mdio_write(0x9c03, regv >> 16)
        self._b.mdio_write(0x9c04, regv & 0xffff)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    def regw(self, regv):
        while not self._b.ddb_idle():
            pass
        self._b.mdio_write(0x9c02, 0x05)
        self._b.mdio_write(0x9c03, regv >> 16)
        self._b.mdio_write(0x9c04, regv & 0xffff)
        self._b.mdio_write(0x9c01, 3)
        self._b.mdio_write(0x9c00, 0x0f0a)
        while self._b.ddb_cip():
            pass

    @property
    def gain_ctrl(self):
        return (self._imc.regr(0x9302) >> 1) & 0b1

    @gain_ctrl.setter
    def gain_ctrl(self, on):
        self._imc.regw_bit(0x9302, 1, on)

    def gain_set(self, ch, gain):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddrs = [0x040a, 0x050a, 0x60a, 0x70a]
            regv = regaddrs[ch] << 16 | gain
            return self.regw(regv)
        elif self.regr(0x0401) == INPHI_VENDORID:
            regaddrs = [0x0410, 0x0510, 0x610, 0x710]
            regv = regaddrs[ch] << 16 | (gain << 8)
            return self.regw(regv)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regaddrs = [0x0414, 0x0514, 0x614, 0x714]
            regv = regaddrs[ch] << 16 | (gain << 8)
            return self.regw(regv)
    @property
    def vendor(self):
        if self.regr(0x0401) == MACOM_VENDORID:
            return 'MACOM'
        elif self.regr(0x0401) == INPHI_VENDORID:
            return 'Inphi'
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            return 'NeoSemi'

    def gain_get(self, ch):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddrs = [0x040B, 0x050B, 0x60B, 0x70B]
            return self.regr(regaddrs[ch])
        elif self.regr(0x0401) == INPHI_VENDORID:
            regaddrs = [0x0411, 0x0511, 0x611, 0x711]
            return self.regr(regaddrs[ch]) >> 8
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regaddrs = [0x0415, 0x0515, 0x615, 0x715]
            return self.regr(regaddrs[ch]) >> 8

    def pkctl_set(self, ch, pkctl):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddrs = [0x040c, 0x050c, 0x60c, 0x70c]
            regv = regaddrs[ch] << 16 | pkctl
            return self.regw(regv)
        elif self.regr(0x0401) == INPHI_VENDORID:
            regaddrs = [0x0412, 0x0512, 0x612, 0x712]
            regv = regaddrs[ch] << 16 | (pkctl << 8)
            return self.regw(regv)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regaddrs = [0x0416, 0x0516, 0x616, 0x716]
            regv = regaddrs[ch] << 16 | (pkctl << 12)
            return self.regw(regv)

    def pkctl_get(self, ch):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddrs = [0x040d, 0x050d, 0x60d, 0x70d]
            return self.regr(regaddrs[ch])
        elif self.regr(0x0401) == INPHI_VENDORID:
            regaddrs = [0x0413, 0x0513, 0x613, 0x713]
            return self.regr(regaddrs[ch]) >> 8
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regaddrs = [0x0417, 0x0517, 0x617, 0x717]
            return self.regr(regaddrs[ch]) >> 12

    def peak_detector(self, ch):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddrs = [0x0405, 0x0407, 0x505, 0x507]
            return self.regr(regaddrs[ch])
        elif self.regr(0x0401) == INPHI_VENDORID:
            regaddrs = [0x0417, 0x0517, 0x617, 0x717]
            # while True:
            #     regv = self.regr(regaddrs[ch])
            #     if regv & 0x1:
            #         return regv >> 6
            regv = self.regr(regaddrs[ch])
            regv = self.regr(regaddrs[ch])
            return regv >> 8
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regaddrs = [0x041d, 0x051d, 0x61d, 0x71d]
            self.regw(0x04100080 | ch)
            regv = self.regr(regaddrs[ch])
            return regv >> 6

    def squelch_set(self, ch, tf):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddr = 0x04080000 + 0x01000000 * ch
            if tf:
                self.regw(regaddr | 1)
            else:
                self.regw(regaddr)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regv = self.regr(0x040d)
            if tf:
                regv |= 1 << ch
            else:
                regv &= ~(1 << ch)
            self.regw(0x040c0000 | regv)
        pass

    def squelch_get(self, ch):
        if self.regr(0x0401) == MACOM_VENDORID:
            regaddr = 0x0409 + 0x0100 * ch
            return self.regr(regaddr)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            regv = self.regr(0x040d)
            return bool(regv & (1 << ch))
        else:
            return 0

    @property
    def squelch_all(self):
        if self.regr(0x0401) == MACOM_VENDORID:
            return self.regr(0x0525)
        elif self.regr(0x0401) == INPHI_VENDORID:
            return self.regr(0x040d)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            return self.regr(0x040d) == 0xf

    @squelch_all.setter
    def squelch_all(self, tf):
        if self.regr(0x0401) == MACOM_VENDORID:
            if tf:
                self.regw(0x05240001)
            else:
                self.regw(0x05240000)
        elif self.regr(0x0401) == INPHI_VENDORID:
            if tf:
                self.regw(0x040c0001)
            else:
                self.regw(0x040c0000)
        elif self.regr(0x0401) == NEOSEMI_VENDORID:
            if tf:
                self.regw(0x040c000f)
            else:
                self.regw(0x040c0000)
        pass


class CDM:
    def __init__(self, broker):
        self._b = broker
        #self._en_12v_x = DPin(broker, 'EN_12V_X')
        #self._en_12v_y = DPin(broker, 'EN_12V_Y')
        self._en_12v_x = DPin(broker, 'EN_15V')
        self._en_12v_y = DPin(broker, 'EN_15V')

        self._en_drv_3v3 = DPin(broker, 'EN_3V3_DRV')
        self._en_drv_4v = DPin(broker, 'EN_4V_DRV')
        #self._mon_12v_x = Ain(broker, 'X_12V_ADC')
        #self._mon_12v_y = Ain(broker, 'Y_12V_ADC')
        self._mon_12v_x = Ain(broker, 'PWR_15V_ADC')
        self._mon_12v_y = Ain(broker, 'PWR_15V_ADC')

        self._mon_drv_3v3 = Ain(broker, 'DRV_3V3_ADC')
        self._mon_drv_4v = Ain(broker, 'DRV_4V_ADC')
        self._vbx = Aout(broker, 'MOD_VBX_DAC')
        self._vby = Aout(broker, 'MOD_VBY_DAC')
        self._eqx = Aout(broker, 'EQ_XP_DAC')
        self._eqy = Aout(broker, 'EQ_YP_DAC')
        self._drb = Aout(broker, 'DRV_4V_DAC')
        self._phxp = Aout(broker, 'PH_XP_DAC')
        self._phxi = Aout(broker, 'PH_XI_DAC')
        self._phxq = Aout(broker, 'PH_XQ_DAC')
        self._phyp = Aout(broker, 'PH_YP_DAC')
        self._phyi = Aout(broker, 'PH_YI_DAC')
        self._phyq = Aout(broker, 'PH_YQ_DAC')
        self._power = False
        self.tec = TEC(broker)
        self.drv = DriverSPI(broker)
        self._spi_rst = DPin(broker, 'UMOD_SPI_RST')

    # def reset(self):
    #     self._spi_rst.state = 0
    #     time.sleep(0.001)
    #     self._spi_rst.state = 1
        
    @property
    def power(self):
        return self._power

    @power.setter
    def power(self, val):
        if val == self._power:
            return
        if val:  # power on
            self._en_12v_x.state = 1
            print("X 15V: {:.3f}".format(self._mon_12v_x.aval))
            self._en_12v_y.state = 1
            print("Y 15V: {:.3f}".format(self._mon_12v_y.aval))
            for i in range(8):
                self._vbx.aval = 1.0 + 1.0 * i
                print("VB_X: {:.3f}".format(self._vbx.aval))
                self._eqx.aval = 1.0 + 1.0 * i
                print("EQ_X: {:.3f}".format(self._eqx.aval))
                self._vby.aval = 1.0 + 1.0 * i
                print("VB_Y: {:.3f}".format(self._vby.aval))
                self._eqy.aval = 1.0 + 1.0 * i
                print("EQ_Y: {:.3f}".format(self._eqy.aval))
            self._en_drv_3v3.state = 1
            print("DRV 3.3V: {:.3f}".format(self._mon_drv_3v3.aval))
            self._en_drv_4v.state = 1
            print("DRV 4.0V: {:.3f}".format(self._mon_drv_4v.aval))
            self._drb.aval = 4.0
            print("DRV_BIAS: {:.3f}".format(self._drb.aval))
            self._phxp.aval = 2.0
            print("PH_XP_DC: {:.3f}".format(self._phxp.aval))
            self._phxi.aval = 2.0
            print("PH_XI_DC: {:.3f}".format(self._phxi.aval))
            self._phxq.aval = 2.0
            print("PH_XQ_DC: {:.3f}".format(self._phxq.aval))
            self._phyp.aval = 2.0
            print("PH_YP_DC: {:.3f}".format(self._phyp.aval))
            self._phyi.aval = 2.0
            print("PH_YI_DC: {:.3f}".format(self._phyi.aval))
            self._phyq.aval = 2.0
            print("PH_YQ_DC: {:.3f}".format(self._phyq.aval))
            
            #self.reset()
            vendor_id = self.drv.regr(0x0401)
            if vendor_id == MACOM_VENDORID:     # MACOM-6408
                self.drv.regw(0x05260001)
                self.drv.regw(0x04243fff)
                self.drv.regw(0x04263fff)
            elif vendor_id == INPHI_VENDORID:    # INPHI-6426
                self.drv.regw(0x04340000)   # Step 1: set Register 0x021a to 0x0000
                self.drv.regw(0x040eff02)   # Step 2: set Register 0x0207 to 0xFF02
            elif vendor_id == NEOSEMI_VENDORID:    # Mercury
                self.drv.regw(0x040a0001)   # Step 1: Reset
                self.drv.regw(0x040e0001)   # Step 2: SPI mode
                pass
            self._power = True
        else:
            self._phxp.aval = 0.0
            print("PH_XP_DC: {:.3f}".format(self._phxp.aval))
            self._phxi.aval = 0.0
            print("PH_XI_DC: {:.3f}".format(self._phxi.aval))
            self._phxq.aval = 0.0
            print("PH_XQ_DC: {:.3f}".format(self._phxq.aval))
            self._phyp.aval = 0.0
            print("PH_YP_DC: {:.3f}".format(self._phyp.aval))
            self._phyi.aval = 0.0
            print("PH_YI_DC: {:.3f}".format(self._phyi.aval))
            self._phyq.aval = 0.0
            print("PH_YQ_DC: {:.3f}".format(self._phyq.aval))
            self._drb.dval = 75
            print("DRV_BIAS: {:.3f}".format(self._drb.aval))
            self._en_drv_4v.state = 0
            time.sleep(1)
            print("DRV 4.0V: {:.3f}".format(self._mon_drv_4v.aval))
            self._en_drv_3v3.state = 0
            print("DRV 3.3V: {:.3f}".format(self._mon_drv_3v3.aval))
            for i in range(8):
                self._eqx.aval = 7.0 - 1.0 * i
                print("EQ_X: {:.3f}".format(self._eqx.aval))
                self._vbx.aval = 7.0 - 1.0 * i
                print("VB_X: {:.3f}".format(self._vbx.aval))
                self._eqy.aval = 7.0 - 1.0 * i
                print("EQ_Y: {:.3f}".format(self._eqy.aval))
                self._vby.aval = 7.0 - 1.0 * i
                print("VB_Y: {:.3f}".format(self._vby.aval))
            self._en_12v_x.state = 0
            print("X 15V: {:.3f}".format(self._mon_12v_x.aval))
            self._en_12v_y.state = 0
            print("Y 15V: {:.3f}".format(self._mon_12v_y.aval))
            self._power = False
