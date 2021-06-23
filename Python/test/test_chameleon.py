import sys
sys.path.append('..')

import unittest
import time
import random
import struct
import ctypes
# import matplotlib as mpl
# import matplotlib.pyplot as plt
# import numpy as np

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api_old import CanopusApi
from chameleon.upgrade import Upgrade

class TestChameleon(unittest.TestCase): 
    def setUp(self):
        '''
        Setup test environment for each test
        '''

        self.b = Broker()
        self.b.port = 'COM9'
        self.dsp = CanopusApi(Canopus(self.b))
        # self.b.TX_DIS = 1
        # self.b.MOD_LOPWR = 1
        # self.b.MOD_RSTn = 0
        # time.sleep(2)
        # self.b.MOD_RSTn = 1

        pass

    def tearDown(self):
        '''
        Teardown test environment for each test
        '''
        pass

    def test_LowPwr(self):
        self.b.TX_DIS = 1
        self.b.MOD_LOPWR = 1
        self.b.MOD_RSTn = 0
        time.sleep(2)
        self.b.MOD_RSTn = 1
        time.sleep(2)
        for i in range(1000):
            seconds = 120*random.random()
            print('test #', i+1, 'timing:', seconds, 's')
            self.b.MOD_LOPWR = 0
            time.sleep(seconds)
            self.b.MOD_LOPWR = 1
            time.sleep(5)
            self.assertEqual(self.b.mdio_read(0xb016), 2, "MOD_LowPwr")
        pass

    def test_ReadyTime(self):
        self.b.MOD_RSTn = 0
        time.sleep(2)
        self.b.MOD_RSTn = 1
        self.b.MOD_LOPWR = 0
        self.b.TX_DIS = 0

        start_ticks = time.time()

        laser_ready = False
        abc_converged = False
        apc_stablized = False
        module_ready = False
        dsp_ism_ready = False

        while True:
            v9008 = self.b.mdio_read(0x9008)
            if 0xffff == v9008:
                continue

            vb016 = self.b.mdio_read(0xb016)
            v9007 = self.b.mdio_read(0x9007)

            if (1 << 3) & v9008 and not laser_ready:
                print("Laser Ready time: ", time.time() - start_ticks)
                laser_ready = True

            if (1 << 4) & v9008 and not abc_converged:
                print("ABC Converged time: ", time.time() - start_ticks)
                abc_converged = True

            if (1 << 5) & v9008 and not apc_stablized:
                print("APC Stablized time: ", time.time() - start_ticks)
                apc_stablized = True

            if 32 == vb016 and (not module_ready):
                print("Module Ready time: ", time.time() - start_ticks)
                module_ready = True
                # self.dsp.ReStartLineIngressDsp(2)

            # if module_ready and 255 != v9007:
            #     self.dsp.ReStartLineIngressDsp(2)
            if 255 == v9007:
                print("DSP RX Lock time: ", time.time() - start_ticks)
                break

            time.sleep(1)
        pass

    def ddm(self):
        current_tx_power = ctypes.c_short(self.b.mdio_read(0xb4a0)).value/100
        print("TX Power :\t", current_tx_power, ' dBm')
        current_rx_power_ave = ctypes.c_short(self.b.mdio_read(0xb4e0)).value/100
        print("RX Power (Ave.) :\t", current_rx_power_ave, ' dBm')
        current_rx_power_soip = ctypes.c_short(self.b.mdio_read(0xb5cf)).value/100
        print("RX Power (SOIP.) :\t", current_rx_power_soip, ' dBm')
        current_module_temp = ctypes.c_short(self.b.mdio_read(0xb02f)).value/256
        print("Module Temperature :\t", current_module_temp, ' degC')
        current_module_voltage = ctypes.c_short(self.b.mdio_read(0xb030)).value/1000
        print("Module Voltage :\t", current_module_voltage, ' V')
        current_frequency = ctypes.c_short(self.b.mdio_read(0xb450)).value + \
            ctypes.c_short(self.b.mdio_read(0xb460)).value * 0.05 / 1000
        print("Module Frequency :\t", current_frequency, ' THz')

    def test_DDM(self):
        # self.b.MOD_LOPWR = 0
        # self.b.TX_DIS = 0

        # while (32 != self.b.mdio_read(0xb016)):
        #     self.ddm()
        #     time.sleep(1)

        # while (255 != self.b.mdio_read(0x9007)):
        #     self.ddm()
        #     time.sleep(1)

        # for i in range(96):
        #     chan = int(random.random()*96)
        #     print("Switching to channel #", chan)
        #     self.b.mdio_write(0xb400, 0xa001 + chan*8)
        #     while not (0x8000 & self.b.mdio_read(0xb050)):
        #         self.ddm()
        #         time.sleep(1)
        for i in range(10):
            self.ddm()
            time.sleep(1)

        pass

    def test_PowerStable(self):
        self.b.TX_DIS = 1
        time.sleep(1)
        self.b.TX_DIS = 0
        while True:
            ms = self.b.mdio_read(0xb016)
            if 32 == ms:
                break
            print('not Ready', hex(ms))
            pass
        for i in range(50):
            print(ctypes.c_short(self.b.mdio_read(0xb4a0)).value/100)
        pass

    def test_DataPath(self):
        for i in range(10):
            self.tDataPath()

    def tDataPath(self):
        self.b.mdio_write_bit(0x9016, 10, 1)

        v9006 = self.b.mdio_read(0x9006)
        chA = v9006 >> 8
        chB = v9006 & 0xffff

        dsp = self.dsp

        dsp.SetOtuClientTestPatternGeneratorConfig(chA, 1, 7, 0, 1) 
        dsp.SetOtuClientTestPatternGeneratorConfig(chB, 1, 7, 0, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(chA, 2, 7, 1)
        dsp.SetOtuClientTestPatternCheckerConfig(chB, 2, 7, 1) 
        dsp.SetOtuClientTestPatternCheckerConfig(chA, 1, 7, 1) 
        dsp.SetOtuClientTestPatternCheckerConfig(chB, 1, 7, 1)

        dsp.TriggerMonitors()
        time.sleep(5)
        dsp.TriggerMonitors()

        # print(dsp.GetOtuTestPatternCheckerStatistics(chA, 2))
        # print(dsp.GetOtuTestPatternCheckerStatistics(chB, 2))
        # print(dsp.GetErrorCorrectionStatistics(chA, 2))
        # print(dsp.GetErrorCorrectionStatistics(chB, 2))
        rsp = dsp.GetErrorCorrectionStatistics(chA, 2)
        print('Channel #1: ', chA, 'Host-side Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
            'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
        self.assertEqual(0, rsp['accum_uncorrected_codeword_count'])
        rsp = dsp.GetErrorCorrectionStatistics(chB, 2)
        print('Channel #2: ', chB, 'Host-side Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
            'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
        self.assertEqual(0, rsp['accum_uncorrected_codeword_count'])
        rsp = dsp.GetOtuTestPatternCheckerStatistics(chA, 2)
        print('Channel #1: ', chA, 'Host-side Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
            'Error Bits: ', rsp['accum_prbs_error_count'])
        self.assertEqual(0, rsp['accum_prbs_error_count'])
        rsp = dsp.GetOtuTestPatternCheckerStatistics(chB, 2)
        print('Channel #2: ', chB, 'Host-side Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
            'Error Bits: ', rsp['accum_prbs_error_count'])
        self.assertEqual(0, rsp['accum_prbs_error_count'])
        rsp = dsp.GetErrorCorrectionStatistics(chA, 1)
        print('Channel #1: ', chA, 'Line-side Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
            'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
        self.assertEqual(0, rsp['accum_uncorrected_codeword_count'])
        rsp = dsp.GetErrorCorrectionStatistics(chB, 1)
        print('Channel #2: ', chB, 'Line-side Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
            'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
        self.assertEqual(0, rsp['accum_uncorrected_codeword_count'])
        rsp = dsp.GetOtuTestPatternCheckerStatistics(chA, 1)
        print('Channel #1: ', chA, 'Line-side Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
            'Error Bits: ', rsp['accum_prbs_error_count'])
        self.assertEqual(0, rsp['accum_prbs_error_count'])
        rsp = dsp.GetOtuTestPatternCheckerStatistics(chB, 1)
        print('Channel #2: ', chB, 'Line-side Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
            'Error Bits: ', rsp['accum_prbs_error_count'])
        self.assertEqual(0, rsp['accum_prbs_error_count'])

        dsp.SetOtuClientTestPatternGeneratorConfig(chA, 2, 7, 0, 0) 
        dsp.SetOtuClientTestPatternGeneratorConfig(chB, 2, 7, 0, 0)
        # dsp.SetOtuClientTestPatternCheckerConfig(chA, 2, 7, 0)
        # dsp.SetOtuClientTestPatternCheckerConfig(chB, 2, 7, 0) 
        dsp.SetOtuClientTestPatternCheckerConfig(chA, 1, 7, 0) 
        dsp.SetOtuClientTestPatternCheckerConfig(chB, 1, 7, 0)

        self.b.mdio_write_bit(0x9016, 10, 0)
        
    def test_SwitchChannel(self):
        v9006 = self.b.mdio_read(0x9006)
        chA = v9006 >> 8
        chB = v9006 & 0xffff
        for i in range(10):
            chan = int(random.random()*96)
            print("="*20,"Switching to channel #", chan)
            self.b.mdio_write(0xb400, 0xa001 + chan*8)
            epoch = time.time()

            while not (0x8000 & self.b.mdio_read(0xb050)):
                time.sleep(0.1)
                pass
            print('MDIO ready timing: ', time.time()-epoch, 's')

            self.b.mdio_write(0x9007, 0)
            while 255 != self.b.mdio_read(0x9007):
                time.sleep(0.1)
                pass
            print('DSP RX Lock timing: ', time.time()-epoch, 's')

            dsp = self.dsp

            dsp.SetOtuClientTestPatternGeneratorConfig(chA, 2, 7, 0, 1) 
            dsp.SetOtuClientTestPatternGeneratorConfig(chB, 2, 7, 0, 1)
            # dsp.SetOtuClientTestPatternCheckerConfig(chA, 2, 7, 1)
            # dsp.SetOtuClientTestPatternCheckerConfig(chB, 2, 7, 1) 
            dsp.SetOtuClientTestPatternCheckerConfig(chA, 1, 7, 1) 
            dsp.SetOtuClientTestPatternCheckerConfig(chB, 1, 7, 1)

            dsp.TriggerMonitors()
            time.sleep(5)
            dsp.TriggerMonitors()

            # print(dsp.GetOtuTestPatternCheckerStatistics(chA, 2))
            # print(dsp.GetOtuTestPatternCheckerStatistics(chB, 2))
            # print(dsp.GetErrorCorrectionStatistics(chA, 2))
            # print(dsp.GetErrorCorrectionStatistics(chB, 2))
            rsp = dsp.GetErrorCorrectionStatistics(chA, 1)
            print('Channel #1: ', chA, 'Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
                'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
            rsp = dsp.GetErrorCorrectionStatistics(chB, 1)
            print('Channel #2: ', chB, 'Pre-FEC BER ', rsp['accum_corrected_error_count']/rsp['accum_bit_count'], 
                'Uncorrected Codeword: ', rsp['accum_uncorrected_codeword_count'])
            rsp = dsp.GetOtuTestPatternCheckerStatistics(chA, 1)
            print('Channel #1: ', chA, 'Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
                'Error Bits: ', rsp['accum_prbs_error_count'])
            rsp = dsp.GetOtuTestPatternCheckerStatistics(chB, 1)
            print('Channel #2: ', chB, 'Post-FEC BER ', rsp['accum_prbs_error_count']/rsp['accum_prbs_bit_count'], 
                'Error Bits: ', rsp['accum_prbs_error_count'])

            dsp.SetOtuClientTestPatternGeneratorConfig(chA, 2, 7, 0, 0) 
            dsp.SetOtuClientTestPatternGeneratorConfig(chB, 2, 7, 0, 0)
            # dsp.SetOtuClientTestPatternCheckerConfig(chA, 2, 7, 0)
            # dsp.SetOtuClientTestPatternCheckerConfig(chB, 2, 7, 0) 
            dsp.SetOtuClientTestPatternCheckerConfig(chA, 1, 7, 0) 
            dsp.SetOtuClientTestPatternCheckerConfig(chB, 1, 7, 0)

            print('-'*10, 'DDM Test', '-'*10)
            for i in range(5):
                self.ddm()
                time.sleep(1)
        pass

    def test_Upgrade(self):
        self.b.MOD_RSTn = 0
        time.sleep(1)
        self.b.MOD_LOPWR = 0
        self.b.TX_DIS = 0
        self.b.MOD_RSTn = 1

        epoch = time.time()
        upgrade = Upgrade(self.b)

        time.sleep(2)

        print('Waiting for module ready ... ', end='', flush=True)
        while not 0x20 == self.b.mdio_read(0xb016):
            time.sleep(0.1)
            pass
        print('done. {} s'.format(time.time() - epoch))

        print('Switching to 193.6THz ... ', end='', flush=True)
        self.b.mdio_write(0xb400, 0xa000 + 369)
        while not 0x8000 == self.b.mdio_read(0xb050) & 0x8000:
            time.sleep(0.1)
            pass
        print('done. {} s'.format(time.time() - epoch))

        frequency = self.b.mdio_read(0xb450) + self.b.mdio_read(0xb460) * 0.05/1000
        self.assertAlmostEqual(frequency, 193.6)

        print('Waiting for DSP RX lock ... ', end='', flush=True)
        while not 255 == self.b.mdio_read(0x9007):
            time.sleep(0.1)
            pass
        print('done. {} s'.format(time.time() - epoch))

        time.sleep(10)

        self.tDataPath()

        for i in range(100):
            print('='*40, i+1)
            status = upgrade.start()
            self.assertEqual(status, 'Success!')
            status = upgrade.download(r'chameleon-merged-fw-020d0d.bin')
            self.assertEqual(status, 'Success!')
            status = upgrade.complete()
            self.assertEqual(status, 'Success!')

            for j in range(2):
                upgrade.activate()

                epoch = time.time()

                time.sleep(5)

                print('Waiting for module ready ... ', end='', flush=True)
                while not 0x20 == self.b.mdio_read(0xb016):
                    time.sleep(0.1)
                    pass
                print('done. {} s'.format(time.time() - epoch))

                print('Waiting for DSP RX lock ... ', end='', flush=True)
                while not 255 == self.b.mdio_read(0x9007):
                    time.sleep(0.1)
                    pass
                print('done. {} s'.format(time.time() - epoch))

                frequency = self.b.mdio_read(0xb450) + self.b.mdio_read(0xb460) * 0.05/1000
                self.assertAlmostEqual(frequency, 193.6)

                time.sleep(10)

                self.tDataPath()

        pass


if __name__ == '__main__':
    unittest.main()