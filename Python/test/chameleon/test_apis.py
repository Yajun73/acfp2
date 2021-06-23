import sys
sys.path.append('../..')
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
from chameleon.laser import Laser

PORTAL = 'COM12'

DELTA_VOLTAGE = 0.01

class TestApis(unittest.TestCase):

    def get_ids_main(self):
        return DPin.IDS[DPin.IDS.index('RX_SFF_0'):DPin.IDS.index('PRG_ALRM1')]

    def get_ids_exp(self):
        return DPin.IDS[DPin.IDS.index('PRG_ALRM1'):DPin.IDS.index('MCU2_SPI0_CS')]

    def get_ids_abc(self):
        return DPin.IDS[DPin.IDS.index('MCU2_SPI0_CS'):]

    def mdio_read(self, addr):
        return self._broker.mdio_read(addr)

    def mdio_write(self, addr, val):
        self._broker.mdio_write(addr, val)
        
    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._broker = Broker()
        self._broker.port = PORTAL
        self.laser = Laser(self._broker)        
        pass

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        # print(DPin.IDS)
        pass

    def test_a_run(self):
       self.assertEqual(1, 1)
       pass
	
    def test_b_run(self):
        self.assertEqual(1, 1)
        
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
        
    def test_itla(self):
        sys.stdout.write('Enable ITLA ... ')
        sys.stdout.flush()
        self.laser.rst_n = 1
        time.sleep(1)
        self.laser.frequency_setting(193.55)
        self.laser.power_setting(15.5)
        time.sleep(1)
        self.laser.dis_n = 1
        sys.stdout.write('done.\n')
        self.assertTrue(True)
        pass
        
    def test_dpin(self):
        dpin = DPin(self._broker, 'PRG_CNTL1')
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 0
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 1
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)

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

    def test_print_dpins(self):
        ids = DPin.IDS
        #ids = self.get_ids_main()
        #ids = self.get_ids_exp()
        #ids = self.get_ids_abc()
        for id in ids:    
            dpin = DPin(self._broker, id)
            print({id: dpin.state})
        pass        

    def test_toggle_dpins(self):
        #ids = DPin.IDS
        #ids = self.get_ids_main()
        #ids = self.get_ids_exp()
        ids = self.get_ids_abc()
        for id in ids:
            if id == 'LOW_PWR_ABC':
                continue                  
            dpin = DPin(self._broker, id)
            if dpin.state == 1:
                dpin.state = 0
                self.assertFalse(dpin.state)
            else:
                dpin.state = 1
                self.assertTrue(dpin.state)
        pass        

    def test_print_ains(self):
        for id in Ain.IDS:
            ain = Ain(self._broker, id)
            print({id: ain.val})
        pass        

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
        HW_VER1 = 0.83
        ain = Ain(self._broker, 'HW_VER_ADC')
        print(ain.val)
        ain = Ain(self._broker, 'IN_3V3_ADC')
        print(ain.val)
        #print([ain.aval, ain.dval])
        #self.assertTrue(abs(ain.aval - HW_VER1) < DELTA_VOLTAGE)
        ain = Ain(self._broker, 'ICR_3V3_ADC')
        print(ain.val)

        dpin = DPin(self._broker, 'PS_EN')
        dpin.state = 1
        self.assertTrue(dpin.state)
        dpin = DPin(self._broker, 'EN_4V_DRV')
        dpin.state = 1
        self.assertTrue(dpin.state)
        ain = Ain(self._broker, 'DRV_4V_ADC')
        print(ain.val)

        dpin = DPin(self._broker, 'EN_4V_DRV')
        dpin.state = 0
        self.assertFalse(dpin.state)
        ain = Ain(self._broker, 'DRV_4V_ADC')
        print(ain.val)

        ain = Ain(self._broker, 'GA_YQ')
        print(ain.val)

        #for id in Ain.IDS:
        #    ain = Ain(self._broker, id)
        #    print({id: ain.val})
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

    def test_aout_ctrl(self):
        aout = Aout(self._broker, 'DRV_4V_DAC')
        ain = Ain(self._broker, 'DRV_4V_ADC')
        #print([aout.val, ain.val])
        #aout.aval = 0.1
        #print([0.1, aout.val, ain.val])
        #aout.aval = 0.2
        #print([0.2, aout.val, ain.val])
        aout.aval = 4.0
        #print([4.0, aout.val, ain.val])
        print([4.0, aout.val])

        #aout.aval = 3.0
        #print([3.0, aout.val, ain.val])

        #aout.dval = 200
        #print([aout.val, ain.val])
        #aout.dval = 75
        #print([aout.val, ain.val])
        pass

    def test_i2c1(self):
        # i2c1 = I2C1(self._broker)
        
        # ltc3884_id = i2c1.rrx(0x60, 0x99, 5)
        # self.assertTrue(ltc3884_id[2:] == b'LTC')
        pass

    def test_imc(self):
        dpin = DPin(self._broker, 'EN_4V_DRV')
        #self.assertFalse(dpin.state)
        #dpin = DPin(self._broker, 'POT_RST_N')
        dpin = DPin(self._broker, 'POT1_RST_N')        
        self.assertTrue(dpin.state)
        #ain = Ain(self._broker, 'MCU2INTERNAL_VREFP')
        #print(ain.aval)
        # self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        #ain = Ain(self._broker, 'MCU2INTERNAL_PVDD')
        # self.assertTrue(abs(ain.aval - 2.5) < DELTA_VOLTAGE)
        #ain = Ain(self._broker, 'MCU2INTERNAL_VREFN')
        # self.assertTrue(abs(ain.aval - 0.0) < DELTA_VOLTAGE)
        aout = Aout(self._broker, 'MOD_VBX_DAC')
        dval = aout.dval
        aout.aval = 8.0
        self.assertTrue(abs(aout.aval - 8.0) < DELTA_VOLTAGE)
        aout.dval = dval
        pass


if __name__ == '__main__':
    unittest.main()
