import sys
sys.path.append('..')

import unittest
import time
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np

from chameleon.broker import Broker
from chameleon.ain import Ain
from chameleon.aout import Aout

class TestRxVoaSweep(unittest.TestCase): 
    def log(self):
        mpd_ac_aval = self.mpd_ac.aval
        mpd_dc_aval = self.mpd_dc.aval
        emi = mpd_ac_aval / mpd_dc_aval        
        self.log_file.write("{},{},{},{},{}\n".format(
            self.trace_r.aval,
            mpd_ac_aval,   
            mpd_dc_aval,
            emi,
            self.getOMI(emi)  
            ))

    def getOMI(self, emi):
        omi = -0.0247 * emi + 5.244 # for 16QAM-PS, 5%
        # omi = -0.0243 * emi + 5.1766 # for QPSK, 5%
        # omi = -0.0029 * emi + 10.004 # for 16QAM-PS, 10%
        # omi = -0.0646 * emi + 10.338 # for QPSK, 10%        
        return omi
        
    def setUp(self):
        '''
        Setup test environment for each test
        '''
        self.broker = Broker()
        self.broker.port = 'COM25'
        self.trace_r = Aout(self.broker, 'TRACE_R')
        self.mpd_ac = Ain(self.broker, 'MPD_AC_ADC')
        self.mpd_dc = Ain(self.broker, 'MPD_DC_ADC')

        self.log_file = open("tracetone-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        self.log_file.write('TRACE_R, MPD_DC_ADC, MPD_DC_ADC, emi, omi\n')
        pass

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        self.log_file.close()
        pass

    def test_sweep(self):
        values = np.arange(0, 20000, 100)
        for value in values:
            self.trace_r.aval = value
            # print(self.trace_r)
            mpd_ac_aval = self.mpd_ac.aval
            mpd_dc_aval = self.mpd_dc.aval
            emi = mpd_ac_aval / mpd_dc_aval                    
            print(self.trace_r.aval, mpd_ac_aval, mpd_dc_aval, emi, self.getOMI(emi))
            time.sleep(1)
            self.log()
        pass

if __name__ == '__main__':
    unittest.main()