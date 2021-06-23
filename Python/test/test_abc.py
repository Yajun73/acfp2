import sys
sys.path.append('..')

import unittest
import time
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
import random

from chameleon.broker import Broker
from chameleon.cdm import CDM
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.dpin import DPin
from chameleon.abc import ABC

random.seed(time.time())

class TestFirmwareABC(unittest.TestCase): 

    def setUp(self):
        '''
        Setup test environment for each test
        '''

        self.broker = Broker()
        self.broker.port = 'COM14'
        self.cdm = CDM(self.broker)
        self.abc = ABC(self.broker)
        self.en5vtx = DPin(self.broker, 'EN_5V_TX')

        # TEC
        self.cdm.tec.target = 50.0
        self.cdm.tec.service = True
        # Power-up
        self.en5vtx.state = 1
        self.cdm.power = True

        # ABC settings
        self.abc.setting = 0, 200, 0, 2
        self.algo = 1
        for ph in range(6):
            self.abc.range_set(ph, (0.0, 4.0))
            self.abc.step_set(ph, 1.0)
        self.abc.service = 0x3f

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        # Deactive all phases of ABC
        self.abc.service = 0x0
        # Power down cdm
        self.cdm.power = False
        self.cdm.tec.service = False
        self.en5vtx.state = 0   
        pass

    def test_abc(self):
        SLEEP_MS = 0.5
        DELTA_VOLTAGE = 0.3

        SAMPLE_INTERVAL = 1
        while True:
            ts = np.arange(0, 60, SAMPLE_INTERVAL)
            xs = []
            ys = []
            for t in ts:
                time.sleep(SAMPLE_INTERVAL)
                phs = [self.cdm._phxp, self.cdm._phxi, self.cdm._phxq, self.cdm._phyp, self.cdm._phyi, self.cdm._phyq]
                dc_vs = []
                demod_vs = []
                # step_vs = []
                for i, ph in enumerate(phs):
                    dc_vs.append(ph.aval)
                    demod_vs.append(self.abc.curr_demod(i))
                    # step_vs.append(self.abc.step_get(i))
                print(dc_vs)
                print(demod_vs)
                # print(step_vs)
                xs.append(dc_vs)
                ys.append(demod_vs)
            fig, axes = plt.subplots(2, 1)
            axes[0].plot(ts, xs)
            axes[0].set_title('ABC Demod Chart')
            axes[0].set_xlabel('time')
            axes[0].set_ylabel('demod')
            axes[0].grid(True)
            axes[1].plot(ts, ys)
            axes[1].set_title('ABC Bias Voltages Chart')
            axes[1].set_xlabel('time')
            axes[1].set_ylabel('PHs Voltage')
            axes[1].grid(True)
            plt.show()
            s = input('Continue? [y/N]:')
            if s != 'y':
                break

        # phs = self.harness.pin_manager.pins('PH_XP PH_XI PH_XQ PH_YP PH_YI PH_YQ'.split())
        # for ph in phs:
        #     print('{}: {}'.format(ph.name, ph.voltage))

        s = input('ABC Pass? [y/N]:')
        self.assertEqual(s, 'y')



if __name__ == '__main__':
    unittest.main()