import sys
sys.path.append('..')
import unittest
import random
import secrets
import time

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.itla import ITLA

PORTAL = 'COM40'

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
        self._l = ITLA(self._b)
        module_state = self._b.mdio_read(0xb016)
        if (0x2 == module_state):
            psen = DPin(self._b, 'PS_EN')
            psen.state = 1
            time.sleep(1)
            # self._l.rst_n=0
            # time.sleep(1)
            # self._l.rst_n=1
            # time.sleep(1)
            self._l.dis_n=0
            # self._l.grid = 0.1
            # self._l.channel = 376
            time.sleep(1)
            self._l.dis_n=1
            self._l.write(0x32, 0x08)
            self.wip()
        # pass


    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        module_state = self._b.mdio_read(0xb016)
        if (0x2 == module_state):
            psen = DPin(self._b, 'PS_EN')
            # self._l.dis_n = 0
            # time.sleep(1)
            # self._l.rst_n = 0
            # time.sleep(1)
            psen.state = 0
        pass

    # def test_sequence_up_switch(self):
    #     # self._l.channel = 376
    #     for channel in range(80):
    #         # self._b.mdio_write(0xb400, 0xa000 | (channel-1)*12 + 1)
    #         epoch = time.time()
    #         self._l.channel = int(((190.7125 - 190.675) + 0.075*(random.randint(0,80)) * 10000 + 1 + 0.5))
    #         self.wip()
    #         print('{:3f}'.format(time.time() - epoch))
    #         print(self._l.frequency, self._l.grid, self._l.channel, self._l.power)
    #         # self.assertAlmostEqual(self._l.frequency, 190.675+(channel)*0.0001)

    #         pass

    # def test_sequence_down_switch(self):
    #     # self._l.channel = 376
    #     for channel in range(20):
    #         # self._b.mdio_write(0xb400, 0xa000 | (channel-1)*12 + 1)
    #         self._l.channel = int(((190.7125 - 190.675) + 0.075*(79-channel)) * 10000 + 1 + 0.5)
    #         self.wip()
    #         time.sleep(1)
    #         print(self._l.frequency, self._l.grid, self._l.channel)
    #         # self.assertAlmostEqual(self._l.frequency, 190.675+(channel)*0.0001)

    #         # pass

    def test_random_switch(self):
        # self._l.channel = 376
        for channel in range(2):
            epoch = time.time()
            self._b.mdio_write(0xb400, 0xa000 | (random.randint(0,80)*12 + 1))
            print(hex(self._b.mdio_read(0xb400)))
            # self._l.channel = int(((190.7125 - 190.675) + 0.075*random.randint(0,80)) * 10000 + 1 + 0.5)
            self.wip()
            # time.sleep(1)
            print('{:3f}'.format(time.time() - epoch))
            print(self._l.frequency, self._l.grid, self._l.channel, self._l.power)
            # self.assertAlmostEqual(self._l.frequency, 190.675+(channel)*0.0001)

if __name__ == '__main__':
    unittest.main()
