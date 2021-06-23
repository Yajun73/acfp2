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

def printBER( error_count , bit_count ):
    if bit_count > 0:
        ber = str(1.0*error_count/bit_count)
    else:
        ber = "unlocked"
    response = ber + " ( error = "+str(error_count)+", bit count = "+str(bit_count)+" )"
    return response

class TestMode(unittest.TestCase): 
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

    def test_400ZR(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass

        print('checking 400GE <==> 400ZR')
        self.b.mdio_write(0x900B, 0xf00)
        time.sleep(0.5)
        self.assertEqual(self.b.mdio_read(0x900b), 0xf16)
        self.assertEqual(self.b.mdio_read(0x9014), 0x400)
        self.assertEqual(self.b.mdio_read(0x9015), 12)
        self.assertEqual(self.b.mdio_read(0x9020), 0x506)
        self.assertEqual(self.b.mdio_read(0x9021), 0x006)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa06)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf06)

        self.b.MOD_LOPWR = 0
        epoch = time.time()
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print('...{}s, done.'.format(time.time() - epoch))
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM
        # self.dsp.SetLineEgressHighSrLaneSkew(0,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(1,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(2,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(3,0)
        # self.dsp.SetLineIngressSkew(0,0)
        # self.dsp.SetLineIngressSkew(1,0)
        # self.dsp.SetLoopbackMode(4, 0, 1)
        epoch = time.time()
        print('DSP RX locking', end='', flush=True)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break
        print('...{}s, done.'.format(time.time() - epoch))

        self.dsp.SetPcsTestPatternGeneratorConfig(4,2,1,1)
        self.dsp.SetPcsTestPatternCheckerConfig(4,1,1,1)

        time.sleep(5)
        self.dsp.TriggerMonitors()
        time.sleep(5)
        self.dsp.TriggerMonitors()

        faw = self.dsp.GetFawErrorStatistics()
        print("FAW...")
        print("    Accum BER     =",printBER(faw["accum_fas_error_count"],faw["accum_fas_bit_count"]))
        print("    Max BER       =",printBER(faw["max_fas_error_count"],faw["max_fas_bit_count"]))
        print("    Min BER       =",printBER(faw["min_fas_error_count"],faw["min_fas_bit_count"]))

        resp = self.dsp.GetErrorCorrectionStatistics(4, 1)
        print('Post-FEC BER ', resp['accum_uncorrected_codeword_count']/resp['accum_codeword_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])

        self.b.mdio_write_bit(0x9016, 10, 0) # enable PM
        self.dsp.SetPcsTestPatternGeneratorConfig(4,2,1,0)
        self.dsp.SetPcsTestPatternCheckerConfig(4,1,1,0)

    def test_400G_16QAM(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass

        print('checking OTUC4 <==> 400G 16QAM SDFEC')
        self.b.mdio_write(0x900B, 0x800)
        self.b.mdio_write(0x9000, 2)
        self.assertEqual(self.b.mdio_read(0x900b), 0x82d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x614)
        self.assertEqual(self.b.mdio_read(0x9015), 36)
        self.assertEqual(self.b.mdio_read(0x9020), 0x542)
        self.assertEqual(self.b.mdio_read(0x9021), 0x042)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa42)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf42)

        print('checking 100GEx4 <==> 400G 16QAM SDFEC')
        # self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 3)
        self.assertEqual(self.b.mdio_read(0x900b), 0x82d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x614)
        self.assertEqual(self.b.mdio_read(0x9015), 36)
        self.assertEqual(self.b.mdio_read(0x9020), 0x575)
        self.assertEqual(self.b.mdio_read(0x9021), 0x075)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa75)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf75)

        print('checking 400GE <==> 400G 16QAM SDFEC')
        # self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 4)
        self.assertEqual(self.b.mdio_read(0x900b), 0x82d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x614)
        self.assertEqual(self.b.mdio_read(0x9015), 36)
        self.assertEqual(self.b.mdio_read(0x9020), 0x566)
        self.assertEqual(self.b.mdio_read(0x9021), 0x066)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa66)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf66)

        print('checking OTL4.2 <==> 100G QPSK SDFEC')
        # self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 1)
        self.assertEqual(self.b.mdio_read(0x900b), 0x82d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x614)
        self.assertEqual(self.b.mdio_read(0x9015), 36)
        self.assertEqual(self.b.mdio_read(0x9020), 0x561)
        self.assertEqual(self.b.mdio_read(0x9021), 0x061)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa61)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf61)

        self.b.MOD_LOPWR = 0
        epoch = time.time()
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print('...{}s, done.'.format(time.time() - epoch))
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM
        # self.dsp.SetLineEgressHighSrLaneSkew(0,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(1,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(2,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(3,0)
        # self.dsp.SetLineIngressSkew(0,0)
        # self.dsp.SetLineIngressSkew(1,0)
        # self.dsp.SetLoopbackMode(4, 0, 1)
        epoch = time.time()
        print('DSP RX locking', end='', flush=True)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break
        print('...{}s, done.'.format(time.time() - epoch))
        self.dsp.SetOtuClientTestPatternGeneratorConfig(0, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(1, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(2, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(3, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(1, 1, 7, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(2, 1, 7, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(3, 1, 7, 1)
        time.sleep(5)
        self.dsp.TriggerMonitors()
        time.sleep(5)
        self.dsp.TriggerMonitors()
        resp = self.dsp.GetErrorCorrectionStatistics(0, 1)
        print('Channel0 Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(0, 1)
        print('Channel0 Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])
        resp = self.dsp.GetErrorCorrectionStatistics(1, 1)
        print('Channel1 Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(1, 1)
        print('Channel1 Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])
        resp = self.dsp.GetErrorCorrectionStatistics(2, 1)
        print('Channel2 Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(2, 1)
        print('Channel2 Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])
        resp = self.dsp.GetErrorCorrectionStatistics(3, 1)
        print('Channel3 Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(3, 1)
        print('Channel3 Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])

        self.b.mdio_write_bit(0x9016, 10, 0) # enable PM
        self.dsp.SetOtuClientTestPatternGeneratorConfig(0, 2, 7, 0, 0)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(1, 2, 7, 0, 0)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(2, 2, 7, 0, 0)
        self.dsp.SetOtuClientTestPatternGeneratorConfig(3, 2, 7, 0, 0)
        self.dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 0)
        self.dsp.SetOtuClientTestPatternCheckerConfig(1, 1, 7, 0)
        self.dsp.SetOtuClientTestPatternCheckerConfig(2, 1, 7, 0)
        self.dsp.SetOtuClientTestPatternCheckerConfig(3, 1, 7, 0)

    def test_100G_QPSK(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass

        print('checking OTUC1 <==> 100G QPSK SDFEC')
        self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 2)
        self.assertEqual(self.b.mdio_read(0x900b), 0x32d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x514)
        self.assertEqual(self.b.mdio_read(0x9015), 180)
        self.assertEqual(self.b.mdio_read(0x9020), 0x542)
        self.assertEqual(self.b.mdio_read(0x9021), 0)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa00)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf00)

        print('checking 100GE <==> 100G QPSK SDFEC')
        # self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 3)
        self.assertEqual(self.b.mdio_read(0x900b), 0x32d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x514)
        self.assertEqual(self.b.mdio_read(0x9015), 180)
        self.assertEqual(self.b.mdio_read(0x9020), 0x534)
        self.assertEqual(self.b.mdio_read(0x9021), 0)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa00)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf00)

        print('checking OTL4.2 <==> 100G QPSK SDFEC')
        # self.b.mdio_write(0x900B, 0x300)
        self.b.mdio_write(0x9000, 1)
        self.assertEqual(self.b.mdio_read(0x900b), 0x32d)
        self.assertEqual(self.b.mdio_read(0x9014), 0x514)
        self.assertEqual(self.b.mdio_read(0x9015), 180)
        self.assertEqual(self.b.mdio_read(0x9020), 0x561)
        self.assertEqual(self.b.mdio_read(0x9021), 0)
        self.assertEqual(self.b.mdio_read(0x9022), 0xa00)
        self.assertEqual(self.b.mdio_read(0x9023), 0xf00)

        self.b.MOD_LOPWR = 0
        epoch = time.time()
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print('...{}s, done.'.format(time.time() - epoch))
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM
        # self.dsp.SetLineEgressHighSrLaneSkew(0,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(1,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(2,0)
        # self.dsp.SetLineEgressHighSrLaneSkew(3,0)
        # self.dsp.SetLineIngressSkew(0,0)
        # self.dsp.SetLineIngressSkew(1,0)
        # self.dsp.SetLoopbackMode(4, 0, 1)
        epoch = time.time()
        print('DSP RX locking', end='', flush=True)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break
        print('...{}s, done.'.format(time.time() - epoch))
        self.dsp.SetOtuClientTestPatternGeneratorConfig(0, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 1)
        time.sleep(5)
        self.dsp.TriggerMonitors()
        time.sleep(5)
        self.dsp.TriggerMonitors()
        resp = self.dsp.GetErrorCorrectionStatistics(0, 1)
        print('Channel Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(0, 1)
        print('Channel Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])

        self.b.mdio_write_bit(0x9016, 10, 0) # enable PM
        self.dsp.SetOtuClientTestPatternGeneratorConfig(0, 2, 7, 0, 0)
        self.dsp.SetOtuClientTestPatternCheckerConfig(0, 1, 7, 0)

    def test_Mode2_FlexO(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass
        print('Provision: Host lane2/3 <==> FOIC1.2 <==> Framer B <==> 100G QPSK SDFEC')
        self.b.mdio_write(0x900B, 0x42d)
        self.b.mdio_write(0x9014, 0x514)
        self.b.mdio_write(0x9015, 180)
        self.b.mdio_write(0x9020, 0x000)
        self.b.mdio_write(0x9021, 0x562)
        self.b.mdio_write(0x9022, 0xa00)
        self.b.mdio_write(0x9023, 0xf00)
        self.b.MOD_LOPWR = 0
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print(' done.')
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM
        self.dsp.SetLineEgressHighSrLaneSkew(0,0)
        self.dsp.SetLineEgressHighSrLaneSkew(1,0)
        self.dsp.SetLineEgressHighSrLaneSkew(2,0)
        self.dsp.SetLineEgressHighSrLaneSkew(3,0)
        self.dsp.SetLineIngressSkew(0,0)
        self.dsp.SetLineIngressSkew(1,0)
        self.dsp.SetLoopbackMode(4, 1, 1)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break
        self.dsp.SetOtuClientTestPatternGeneratorConfig(1, 2, 7, 0, 1)
        self.dsp.SetOtuClientTestPatternCheckerConfig(1, 1, 7, 1)
        time.sleep(5)
        self.dsp.TriggerMonitors()
        time.sleep(5)
        self.dsp.TriggerMonitors()
        resp = self.dsp.GetErrorCorrectionStatistics(1, 1)
        print('Channel Pre-FEC BER ', resp['accum_corrected_error_count']/resp['accum_bit_count'], 
            'Uncorrected Codeword: ', resp['accum_uncorrected_codeword_count'])
        resp = self.dsp.GetOtuTestPatternCheckerStatistics(1, 1)
        print('Channel Post-FEC BER ', resp['accum_prbs_error_count']/resp['accum_prbs_bit_count'], 
            'Error Bits: ', resp['accum_prbs_error_count'])
        pass

    def Ethernet_DataPath(self):
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM

        self.dsp.SetPcsTestPatternGeneratorConfig(0,2,2,1)
        self.dsp.SetPcsTestPatternGeneratorConfig(1,2,2,1)
        self.dsp.SetPcsTestPatternGeneratorConfig(2,2,2,1)
        self.dsp.SetPcsTestPatternGeneratorConfig(3,2,2,1)
        self.dsp.SetPcsTestPatternCheckerConfig(0,1,2,1)
        self.dsp.SetPcsTestPatternCheckerConfig(1,1,2,1)
        self.dsp.SetPcsTestPatternCheckerConfig(2,1,2,1)
        self.dsp.SetPcsTestPatternCheckerConfig(3,1,2,1)

        for i in range(2):
            self.dsp.TriggerMonitors()
            self.dsp.GetFawErrorStatistics() # discrad the first reading
            time.sleep(5)
            self.dsp.TriggerMonitors()
            faw = self.dsp.GetFawErrorStatistics()
            print("FAW...")
            print("    Accum BER     =",printBER(faw["accum_fas_error_count"],faw["accum_fas_bit_count"]))
            print("    Max BER       =",printBER(faw["max_fas_error_count"],faw["max_fas_bit_count"]))
            print("    Min BER       =",printBER(faw["min_fas_error_count"],faw["min_fas_bit_count"]))
            
            self.dsp.TriggerMonitors()
            self.dsp.GetErrorCorrectionStatistics(0,1) # discrad the first reading
            self.dsp.GetErrorCorrectionStatistics(1,1)
            self.dsp.GetErrorCorrectionStatistics(2,1)
            self.dsp.GetErrorCorrectionStatistics(3,1)
            time.sleep(5)
            self.dsp.TriggerMonitors()
            post_fec_a = self.dsp.GetErrorCorrectionStatistics(0,1)
            post_fec_b = self.dsp.GetErrorCorrectionStatistics(1,1)
            post_fec_c = self.dsp.GetErrorCorrectionStatistics(2,1)
            post_fec_d = self.dsp.GetErrorCorrectionStatistics(3,1)
            print("Line Post-FEC BER (Ch A)..")
            print("    Accum BER     =",printBER(post_fec_a["accum_uncorrected_codeword_count"],post_fec_a["accum_codeword_count"]))
            print("    Max BER       =",printBER(post_fec_a["max_uncorrected_codeword_count"],post_fec_a["max_codeword_count"]))
            print("    Min BER       =",printBER(post_fec_a["min_uncorrected_codeword_count"],post_fec_a["min_codeword_count"]))

            print("Line Post-FEC BER (Ch B)..")
            print("    Accum BER     =",printBER(post_fec_b["accum_uncorrected_codeword_count"],post_fec_b["accum_codeword_count"]))
            print("    Max BER       =",printBER(post_fec_b["max_uncorrected_codeword_count"],post_fec_b["max_codeword_count"]))
            print("    Min BER       =",printBER(post_fec_b["min_uncorrected_codeword_count"],post_fec_b["min_codeword_count"]))

            print("Line Post-FEC BER (Ch C)..")
            print("    Accum BER     =",printBER(post_fec_c["accum_uncorrected_codeword_count"],post_fec_c["accum_codeword_count"]))
            print("    Max BER       =",printBER(post_fec_c["max_uncorrected_codeword_count"],post_fec_c["max_codeword_count"]))
            print("    Min BER       =",printBER(post_fec_c["min_uncorrected_codeword_count"],post_fec_c["min_codeword_count"]))

            print("Line Post-FEC BER (Ch D)..")
            print("    Accum BER     =",printBER(post_fec_d["accum_uncorrected_codeword_count"],post_fec_d["accum_codeword_count"]))
            print("    Max BER       =",printBER(post_fec_d["max_uncorrected_codeword_count"],post_fec_d["max_codeword_count"]))
            print("    Min BER       =",printBER(post_fec_d["min_uncorrected_codeword_count"],post_fec_d["min_codeword_count"]))
        
        self.b.mdio_write_bit(0x9016, 10, 0) # enable PM
        pass

    def test_EthDataPath(self):
        self.Ethernet_DataPath()

    def test_Mode9_Eth(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass
        print('Provision: 4x100GE-bjsr <==> 400G 16QAM SDFEC HSR')
        self.b.mdio_write(0x900B, 0x52d)
        self.b.mdio_write(0x9014, 0x614)
        self.b.mdio_write(0x9015, 36)
        self.b.mdio_write(0x9020, 0x074)
        self.b.mdio_write(0x9021, 0x574)
        self.b.mdio_write(0x9022, 0xa74)
        self.b.mdio_write(0x9023, 0xf74)
        self.b.MOD_LOPWR = 0
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print(' done.')
        self.b.mdio_write_bit(0x9016, 10, 1) # disable PM
        self.dsp.SetLineEgressHighSrLaneSkew(0,0)
        self.dsp.SetLineEgressHighSrLaneSkew(1,0)
        self.dsp.SetLineEgressHighSrLaneSkew(2,0)
        self.dsp.SetLineEgressHighSrLaneSkew(3,0)
        self.dsp.SetLineIngressSkew(0,0)
        self.dsp.SetLineIngressSkew(1,0)
        self.dsp.SetLoopbackMode(4, 0, 1)
        self.dsp.SetLoopbackMode(4, 1, 1)
        self.dsp.SetLoopbackMode(4, 2, 1)
        self.dsp.SetLoopbackMode(4, 3, 1)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break

        self.Ethernet_DataPath()
        pass

    def test_Mode10_Eth(self):
        print('Module into low power')
        self.b.MOD_LOPWR = 1
        while not 2 == self.b.mdio_read(0xb016):
            pass
        print('Provision: 4x100GE-bjlr <==> 400G 16QAM SDFEC LSR')
        self.b.mdio_write(0x900B, 0xf15)
        self.b.mdio_write(0x9014, 0x614)
        self.b.mdio_write(0x9015, 36)
        self.b.mdio_write(0x9020, 0x575)
        self.b.mdio_write(0x9021, 0x075)
        self.b.mdio_write(0x9022, 0xf75)
        self.b.mdio_write(0x9023, 0xa75)
        self.b.MOD_LOPWR = 0
        print('Module into ready', end='', flush=True)
        while not 32 == self.b.mdio_read(0xb016):
            pass
        print(' done.')
        self.dsp.SetLineEgressLowSrLaneSkew(0,0,0)
        self.dsp.SetLineEgressLowSrLaneSkew(1,0,0)
        self.dsp.SetLineEgressLowSrLaneSkew(2,0,0)
        self.dsp.SetLineEgressLowSrLaneSkew(3,0,0)
        self.dsp.SetLineIngressSkew(0,0)
        self.dsp.SetLineIngressSkew(1,0)
        self.dsp.SetLoopbackMode(4, 0, 1)
        self.dsp.SetLoopbackMode(4, 1, 1)
        self.dsp.SetLoopbackMode(4, 2, 1)
        self.dsp.SetLoopbackMode(4, 3, 1)
        while True:
            resp = self.dsp.GetIngressSmInformation()
            if 255 == resp['state']:
                break
        
        self.Ethernet_DataPath()
        pass

if __name__ == '__main__':
    unittest.main()