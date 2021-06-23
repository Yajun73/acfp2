import sys
sys.path.append('..')

import unittest
import time
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np

from chameleon.broker import Broker
from chameleon.cdm import CDM
from chameleon.ain import Ain

class TestBiasSweep(unittest.TestCase): 
    def log(self):
        self.log_file.write("{},{},{},{},{},{},{},{},{},{},{},{},{}\n".format(
            self.cdm._phxi.aval,
            self.cdm._phxq.aval,
            self.cdm._phxp.aval,
            self.cdm._phyi.aval,
            self.cdm._phyq.aval,
            self.cdm._phyp.aval,
            self.xympd_current, self.xympd_adc,     
            self.cdm._vbx.aval, self.cdm._vby.aval,
            self.cdm._eqx.aval, self.cdm._eqy.aval,
            self.cdm._drb.aval     
            ))

    def setUp(self):
        '''
        Setup test environment for each test
        '''

        self.broker = Broker()
        self.broker.port = 'COM38'
        self.cdm = CDM(self.broker)

        self.log_file = open("Chameleon-SWEEP-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
        self.log_file.write('PH_XI, PH_XQ, PH_XP, PH_YI, PH_YQ, PH_YP, MPD(uA), MPD(ADC), VBX, VBY, EQX, EQY, DRB\n')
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
        SLEEP_MS = 0.05
        START_VOLTAGES = [2.0, 2.0, 2.0, 2.0, 2.0, 2.0]
        DELTA_VOLTAGE = 0.3

        self.assertTrue(abs(self.cdm._vbx.aval - 9.4) < DELTA_VOLTAGE)
        self.assertTrue(abs(self.cdm._vby.aval - 9.4) < DELTA_VOLTAGE)
        self.assertTrue(abs(self.cdm._mon_drv_3v3.aval - 3.3) < DELTA_VOLTAGE)
        self.assertTrue(abs(self.cdm._drb.aval - 4.5) < DELTA_VOLTAGE)

        phs = [self.cdm._phxp, self.cdm._phxi, self.cdm._phxq, self.cdm._phyp, self.cdm._phyi, self.cdm._phyq]
        for i, ph in enumerate(phs):
            ph.aval = START_VOLTAGES[i]
            time.sleep(SLEEP_MS) # wait 50ms for it to be stable
            self.assertTrue(abs(ph.aval - START_VOLTAGES[i]) < DELTA_VOLTAGE)

        PH_VOLTAGE_STEP = 0.001
        SAMPLE_COUNT = 3
        SAMPLE_INTERVAL = 0.1
        ph_vs = np.arange(0.0, 4.5, PH_VOLTAGE_STEP)
        xy_mpd = Ain(self.broker, 'MZ_MPD1_DC_ADC')
        for i, ph in enumerate(phs):
            with self.subTest(ph=ph):
                # xy_mpd_currents = []
                # xy_mpd_samples = []
                for ph_v in ph_vs:
                    ph.aval = ph_v
                    print(ph)
                    time.sleep(SLEEP_MS)
                    current = 0.0
                    adc_count = 0
                    for j in range(SAMPLE_COUNT):
                        current += xy_mpd.aval * 1e6
                        adc_count += xy_mpd.dval
                        time.sleep(SAMPLE_INTERVAL)
                    self.xympd_current = current/SAMPLE_COUNT
                    self.xympd_adc = adc_count/SAMPLE_COUNT
                    # xy_mpd_currents.append(current/SAMPLE_COUNT)
                    # xy_mpd_samples.append(adc_count/SAMPLE_COUNT)
                    self.log()
                # fig, ax = plt.subplots(1, 1)
                # ax2 = ax.twinx()
                # ax.plot(ph_vs, xy_mpd_samples)
                # ax2.plot(ph_vs, xy_mpd_currents)
                # ax.set_title("%s Sweep" % ph.id)
                # ax.set_xlabel("Bias DC (V)")
                # ax.set_ylabel("%s ADC Count" % xy_mpd.id)
                # ax2.set_ylabel("%s Currents (uA)" % xy_mpd.id)
                # ax.grid(True)
                # plt.show()
                # s = input('%s Sweep Pass? [y/N]:' % ph.id)
                # self.assertEqual(s, 'y')
                ph.aval = START_VOLTAGES[i]
                time.sleep(SLEEP_MS)
        pass

if __name__ == '__main__':
    unittest.main()