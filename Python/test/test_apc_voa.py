import sys
sys.path.append('..')

import unittest
import time
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
import ctypes

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.apc import APC

class TestRxVoaSweep(unittest.TestCase): 
    def log(self):
        self.log_file.write("{},{},{},{},{}\n".format(
            self.txvoa.aval,
            self.txvoa.dval,   
            self._mpd_before,  
            self._mpd_after,  
            self._ddm_txpwr,  
            ))

    def setUp(self):
        '''
        Setup test environment for each test
        '''

        self.broker = Broker()
        self.broker.port = 'COM25'
        self.apc = APC(self.broker)        
        self.txvoa = Aout(self.broker, 'TX_VOA_DAC')
        self.mpd_after = Ain(self.broker, 'MPD_DC_ADC')
        self.mpd_before = Ain(self.broker, 'MZ_MPD1_DC_ADC')

        self.apc.service = 0

        self.log_file = open("Chameleon-txvoa-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        self.log_file.write('TX_VOA_DAC_AVAL, TX_VOA_DAC_DVAL, before_MPD_DC_ADC, after, ddm TX POWER, \n')        
        
        # TEC
        # self.cdm.tec.target = 50.0
        # self.cdm.tec.active = True
        # Power-up 
        # self.cdm.power = True

        pass

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''

        # self.cdm.power = False
        # self.cdm.tec.active = False
        self.log_file.close()
        pass

    def test_sweep(self):
        VOLTAGE_STEP = 0.1
        SAMPLE_COUNT = 3
        SLEEP_MS = 0.1
        SAMPLE_INTERVAL = 0.01
        txvoa_vs = np.arange(0.0, 7, VOLTAGE_STEP)
        for txvoa_v in txvoa_vs:
            self.txvoa.aval = txvoa_v
            print(self.txvoa)
            time.sleep(SLEEP_MS)
            adc_count = 0
            adc1_count = 0
            for j in range(SAMPLE_COUNT):
                adc_count += self.mpd_before.dval
                adc1_count += self.mpd_after.dval
                time.sleep(SAMPLE_INTERVAL)
            self._mpd_before = adc_count/SAMPLE_COUNT
            self._mpd_after = adc1_count/SAMPLE_COUNT            
            self._ddm_txpwr = ctypes.c_short(self.broker.mdio_read(0xb4a0)).value
                        
            self.log()
        pass

if __name__ == '__main__':
    unittest.main()