import sys
sys.path.append('..')
import unittest
import random
import secrets
import time

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.itla import ITLA
from chameleon.ddm import DDM

PORTAL = 'COM19'

class TestITLA(unittest.TestCase):
    def wip(self):
        while (0x10 != self._l.read(0x00)):
            time.sleep(0.1)
            pass

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._b = Broker()
        self._b.port = PORTAL
        self._ddm = DDM(self._b)

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    def test_siop(self):
        while(1):
            print(self._ddm.siop)
            time.sleep(0.2)
            # epoch = time.time()
            # self._b.mdio_write(0xb400, 0xa000 | (random.randint(0,80)*12 + 1))
            # print(hex(self._b.mdio_read(0xb400)))
            # # self._l.channel = int(((190.7125 - 190.675) + 0.075*random.randint(0,80)) * 10000 + 1 + 0.5)
            # self.wip()
            # # time.sleep(1)
            # print('{:3f}'.format(time.time() - epoch))
            # print(self._l.frequency, self._l.grid, self._l.channel, self._l.power)
            # self.assertAlmostEqual(self._l.frequency, 190.675+(channel)*0.0001)

if __name__ == '__main__':
    unittest.main()
