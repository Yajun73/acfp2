import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct

from chameleon.broker import Broker
from chameleon.dpin import DPin
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.canopus import Canopus

PORTAL = 'COM16'
DELTA_VOLTAGE = 0.05

class TestCanopus(unittest.TestCase):

    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self._broker = Broker()
        self._broker.port = PORTAL
        self._dsp = Canopus(self._broker)
        # self._psen = DPin(self._broker, 'PS_EN')
        # self._en5vtx = DPin(self._broker, 'EN_5V_TX')
        self._rstn = DPin(self._broker, 'DSP_RST_N')
        # self._psen.state = 1
        # self._en5vtx.state = 1
        print('Phase 1: Power-Up and Hardware Reset...')
        self._dsp.power(1)
        self._rstn.state = 0
        time.sleep(0.001)
        self._rstn.state = 1
        pass


    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        self._dsp.power(0)
        # self._en5vtx.state = 0
        # self._psen.state = 0
        # pass

    def test_Canopus(self):
        epoch = time.time()
        # sys.stdout.write("Power Rails Checking ... ")
        # sys.stdout.flush()
        # for i in range(10):
        #     self.assertLessEqual(self._dsp._vdd18.aval, 1.84)
        #     self.assertGreaterEqual(self._dsp._vdd18.aval, 1.76)
        #     self.assertLessEqual(self._dsp._vdd.aval, 0.6505)
        #     self.assertGreaterEqual(self._dsp._vdd.aval, 0.5)
        #     self.assertLessEqual(self._dsp._vddm.aval, 0.788)
        #     self.assertGreaterEqual(self._dsp._vddm.aval, 0.712)
        #     self.assertLessEqual(self._dsp._vdda.aval, 0.960)
        #     self.assertGreaterEqual(self._dsp._vdda.aval, 0.922)
        #     self.assertLessEqual(self._dsp._vdda12.aval, 1.23)
        #     self.assertGreaterEqual(self._dsp._vdda12.aval, 1.17)
        # print('{:.3f} s'.format(time.time() - epoch))
        # print('VDD18: {:.3f}'.format(self._dsp._vdd18.aval))
        # print('VDD: {:.3f}'.format(self._dsp._vdd.aval))
        # print('VDDM: {:.3f}'.format(self._dsp._vddm.aval))
        # print('VDDA: {:.3f}'.format(self._dsp._vdda.aval))
        # print('VDDA12: {:.3f}'.format(self._dsp._vdda12.aval))

        # Phase 2: Host SPI Communication Bring Up
        epoch = time.time()
        sys.stdout.write('Phase 2: Host SPI Communication Bring Up ... ')
        sys.stdout.flush()
        self._dsp.bringup_host_spi()
        print('{:.3f} s'.format(time.time() - epoch))

        # Phase 3: Load and Boot Firmware
        epoch = time.time()
        sys.stdout.write('Phase 3: Load and Boot Firmware ... ')
        sys.stdout.flush()
        self._dsp.load_firmware()
        print('{:.3f} s'.format(time.time() - epoch))

        # Step 5: Verify Successful FW load
        # time.sleep(3)
        print('Verify Successful FW load')
        regv = self._dsp.rr(0x0800005c)
        self.assertTrue(regv & 0x1)

        # print('Firmware version: {:x}'.format(struct.unpack('<I', self._dsp.ReadFirmwareInformation()[4:8])))
        # print('Chip ID: {:x}'.format(struct.unpack('B', self._dsp.GetChipId()[4:5])))

        # Phase 4: Check Firmware Response (optional)
        epoch = time.time()
        sys.stdout.write('Check Firmware API Response with Echo ... ')
        sys.stdout.flush()
        for i in range(1):
            data = secrets.token_bytes(504)
            # request = b'\x00\x02\x01\x00\xfc\x01\x00\x00' + data
            # response = self._dsp.api(request)
            response = self._dsp.Echo(data)
            self.assertEqual(response[4:], data)
        print('{:.3f} s'.format(time.time() - epoch))
        pass

if __name__ == '__main__':
    unittest.main()
