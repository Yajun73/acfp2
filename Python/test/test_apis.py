import sys
sys.path.append('..')
import unittest
import random
import secrets
import time

from chameleon.broker import Broker
from chameleon.version import Version
from chameleon.dpin import DPin
from chameleon.i2c1 import I2C1
from chameleon.flash import Flash
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.imc import IMC

PORTAL = 'COM15'

DELTA_VOLTAGE = 0.01

class TestApis(unittest.TestCase):

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._broker = Broker()
        self._broker.port = PORTAL
        pass


    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    def test_mdio(self):
        self.assertEqual(self.mdio_read(0x9fff), 0x0000)
        val = random.randint(0, 0xffff)
        self.mdio_write(0x9fff, val)
        self.assertEqual(self.mdio_read(0x9fff), val)
        self.mdio_write(0x9fff, 0x0000)
        pass

    def test_unknown(self):
        self.mdio_write(0x9c00, 0x0fff)
        self.assertEqual(self.mdio_read(0x9c00), 0x0302)
        self.assertEqual(self.mdio_read(0x9c00), 0x0001)

    def test_version(self):
        ver = Version(self._broker)
        self.assertTrue(ver.valid)
        # print(ver)
        pass

    def test_dpin(self):
        dpin = DPin(self._broker, 'PRG_CNTL1')
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 0
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 1
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)

        dpin = DPin(self._broker, 'PRG_CNTL2')
        self.assertEqual(self._broker.PRG_CNTL2, dpin.state)
        self._broker.PRG_CNTL2 = 0
        self.assertEqual(self._broker.PRG_CNTL2, dpin.state)
        self._broker.PRG_CNTL2 = 1
        self.assertEqual(self._broker.PRG_CNTL2, dpin.state)

        dpin = DPin(self._broker, 'PRG_CNTL3')
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)
        self._broker.PRG_CNTL3= 0
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)
        self._broker.PRG_CNTL3 = 1
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)

        dpin = DPin(self._broker, 'RX_LOS')
        self.assertEqual(self._broker.RX_LOS, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.RX_LOS, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.RX_LOS, dpin.state)

        dpin = DPin(self._broker, 'GLB_ALRM_N')
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)

        dpin = DPin(self._broker, 'PRG_ALRM1')
        self.assertEqual(self._broker.PRG_ALRM1, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.PRG_ALRM1, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.PRG_ALRM1, dpin.state)

        dpin = DPin(self._broker, 'PRG_ALRM2')
        self.assertEqual(self._broker.PRG_ALRM2, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.PRG_ALRM2, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.PRG_ALRM2, dpin.state)

        dpin = DPin(self._broker, 'PRG_ALRM3')
        self.assertEqual(self._broker.PRG_ALRM3, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.PRG_ALRM3, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.PRG_ALRM3, dpin.state)

        dpin = DPin(self._broker, 'PS_EN')
        self.assertTrue(dpin.state)

    def test_flash(self):
        flash = Flash(self._broker)
        self.assertEqual(flash.id, '016017ff')
        TEST_SECTOR = 2047
        flash.erase_sector(TEST_SECTOR)
        self.assertEqual(flash.status, '00')
        data = secrets.token_bytes(256)
        flash.program(TEST_SECTOR * 16 * 256, data)
        self.assertEqual(flash.status, '00')
        data = ''.join(format(b, '02x') for b in data)
        rb_data = flash.read(TEST_SECTOR * 16 * 256, 256)
        self.assertEqual(data, rb_data)
        flash.erase_sector(TEST_SECTOR)
        self.assertEqual(flash.status, '00')
        pass

    def test_ain(self):
        HW_VER1 = 0.0
        HW_VER2 = 0.5
        HW_VER3 = 1.0
        HW_VER4 = 1.5
        ain = Ain(self._broker, 'HW_VER_ADC')
        self.assertTrue(abs(ain.aval - HW_VER1) < DELTA_VOLTAGE)
        # for id in Ain.IDS:
        #     ain = Ain(self._broker, id)
        #     print({id: ain.val})
        ain = Ain(self._broker, 'MCU1INTERNAL_VREFP')
        self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        ain = Ain(self._broker, 'MCU1INTERNAL_PVDD')
        self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        ain = Ain(self._broker, 'MCU1INTERNAL_VREFN')
        self.assertTrue(abs(ain.aval - 0.0) < DELTA_VOLTAGE)
        pass

    def test_aout(self):
        aout = Aout(self._broker, 'DRV_4V_DAC')
        self.assertEqual(aout.dval, 75)
        for i in range(10):
            v = i * 0.1
            aout.aval = v
            self.assertTrue(abs(aout.aval - v) < DELTA_VOLTAGE)
        aout.dval = 75
        pass

    def test_i2c1(self):
        # i2c1 = I2C1(self._broker)
        
        # ltc3884_id = i2c1.rrx(0x60, 0x99, 5)
        # self.assertTrue(ltc3884_id[2:] == b'LTC')
        pass

    def test_imc(self):
        dpin = DPin(self._broker, 'EN_4V_DRV')
        self.assertFalse(dpin.state)
        dpin = DPin(self._broker, 'POT_RST_N')
        self.assertTrue(dpin.state)
        ain = Ain(self._broker, 'MCU2INTERNAL_VREFP')
        print(ain.aval)
        # self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        ain = Ain(self._broker, 'MCU2INTERNAL_PVDD')
        # self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        ain = Ain(self._broker, 'MCU2INTERNAL_VREFN')
        # self.assertTrue(abs(ain.aval - 0.0) < DELTA_VOLTAGE)
        aout = Aout(self._broker, 'MOD_VBX_DAC')
        dval = aout.dval
        aout.aval = 8.0
        self.assertTrue(abs(aout.aval - 8.0) < DELTA_VOLTAGE)
        aout.dval = dval
        pass

    def mdio_read(self, addr):
        return self._broker.mdio_read(addr)


    def mdio_write(self, addr, val):
        self._broker.mdio_write(addr, val)


if __name__ == '__main__':
    unittest.main()
