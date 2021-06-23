import sys
sys.path.append('..')
import unittest
import random
import secrets
import time

from chameleon.broker import Broker
from chameleon.dpin import DPin


PORTAL = 'COM39'


class TestPcbaGpio(unittest.TestCase):

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._broker = Broker()
        self._broker.port = PORTAL
        self._broker.MOD_RSTn = 1
        self._broker.MOD_LOPWR = 1
        pass


    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    def test_OT1(self):
        # self.assertEqual(self.mdio_read(0x9fff), 0x0000)
        val = random.randint(0, 0xffff)
        self.mdio_write(0x9fff, val)
        self.assertEqual(self.mdio_read(0x9fff), val)
        self.mdio_write(0x9fff, 0x0000)
        pass

    def test_OT2(self):
        self.mdio_write(0xb007, 0)
        dpin = DPin(self._broker, 'PRG_CNTL1')
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 0
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)
        self._broker.PRG_CNTL1 = 1
        self.assertEqual(self._broker.PRG_CNTL1, dpin.state)

        self.mdio_write(0xb006, 0)
        dpin = DPin(self._broker, 'PRG_CNTL2')
        self.assertEqual(self._broker.PRG_CNTL2, dpin.state)
        self._broker.PRG_CNTL2= 0
        self.assertEqual(self._broker.PRG_CNTL2, dpin.state)
        self._broker.PRG_CNTL2 = 1
        self.assertEqual(self._broker.PRG_CNTL, dpin.state)

        self.mdio_write(0xb005, 0)
        dpin = DPin(self._broker, 'PRG_CNTL3')
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)
        self._broker.PRG_CNTL3= 0
        time.sleep(0.5)
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)
        self._broker.PRG_CNTL3 = 1
        self.assertEqual(self._broker.PRG_CNTL3, dpin.state)

    def test_OT3(self):
        dpin = DPin(self._broker, 'TX_DIS')
        self.assertEqual(self._broker.TX_DIS, dpin.state)
        self._broker.TX_DIS= 0
        self.assertEqual(self._broker.TX_DIS, dpin.state)
        self._broker.TX_DIS = 1
        self.assertEqual(self._broker.TX_DIS, dpin.state)      

    def test_OT4(self):
        dpin = DPin(self._broker, 'LOW_PWR')
        self.assertEqual(self._broker.MOD_LOPWR, dpin.state)
        self._broker.MOD_LOPWR= 0
        self.assertEqual(self._broker.MOD_LOPWR, dpin.state)
        self._broker.MOD_LOPWR = 1
        self.assertEqual(self._broker.MOD_LOPWR, dpin.state)

    def test_OT5(self):
        val = random.randint(0, 0xffff)
        self.mdio_write(0x9fff, val)
        self.assertEqual(self.mdio_read(0x9fff), val)
        self._broker.MOD_RSTn = 0
        time.sleep(0.5)
        self.assertEqual(self.mdio_read(0x9fff), 0xffff)
        self._broker.MOD_RSTn = 1
        time.sleep(0.5)
        val = random.randint(0, 0xffff)
        self.mdio_write(0x9fff, val)
        self.assertEqual(self.mdio_read(0x9fff), val) 


    def test_OT6(self):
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

    def test_OT7(self):
        dpin = DPin(self._broker, 'RX_LOS')
        val = self.mdio_read(0xb029) 
        val1 = val & (~(0x20))
        self.mdio_write(0xb029, val1)
        self.assertEqual(self._broker.RX_LOS, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.RX_LOS, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.RX_LOS, dpin.state)
        self.mdio_write(0xb029, val)

    def test_OT8(self):
        self.assertEqual(self._broker.MOD_ABS, 0)

    def test_OT9(self):    
        dpin = DPin(self._broker, 'GLB_ALRM_N')
        val = self.mdio_read(0xb029) 
        val1 = val & (~(0x8000))
        self.mdio_write(0xb029, val1)        
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)
        dpin.state = 0
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)
        dpin.state = 1
        self.assertEqual(self._broker.GLB_ALRMn, dpin.state)
        self.mdio_write(0xb029, val)

    def mdio_read(self, addr):
        return self._broker.mdio_read(addr)


    def mdio_write(self, addr, val):
        self._broker.mdio_write(addr, val)

if __name__ == '__main__':
    unittest.main()
