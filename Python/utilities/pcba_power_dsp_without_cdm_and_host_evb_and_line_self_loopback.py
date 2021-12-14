import sys
sys.path.append('..')
import unittest
import random
import secrets
import time
import struct


from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.dpin import DPin
from chameleon.ain import Ain
from chameleon.aout import Aout
from chameleon.abc import ABC

PORTAL = 'COM3'

if __name__ == '__main__':
    b = Broker()
    b.port = PORTAL
    b.enter_vendor_password()
    sys.stdout.write('Enable PS_EN and EN_5V_TX ... ')
    sys.stdout.flush()

    ps_en = DPin(b, 'EN_PS')
    en5vtx = DPin(b, 'EN_5V_TX')

    ps_en.state = 1
    time.sleep(1)
    en5vtx.state = 1
    time.sleep(1)
    print("done.")

    sys.stdout.write('Powering up DSP ... ')
    sys.stdout.flush()

    dsp = Canopus(b)

    dsp.startup()
    while 9 != dsp.state(): pass
    sys.stdout.write('Done.\n')

    time.sleep(10)

    print('VDD18: {:.3f}'.format(dsp._vdd18.aval))
    print('VDD: {:.3f}'.format(dsp._vdd.aval))
    print('VDDM: {:.3f}'.format(dsp._vddm.aval))
    print('VDDA: {:.3f}'.format(dsp._vdda.aval))
    print('VDDA12: {:.3f}'.format(dsp._vdda12.aval))
    
    print('check DSP ingress status without loopback')
    # print(dsp.GetLineIngressDspStatus())
    print(dsp.get_line_ingress_status())

    sys.stdout.write('Enable DSP Host Far Loopback ... ')
    sys.stdout.flush()

    dsp.SetLineIngressSkew(0,0)
    dsp.SetLineIngressSkew(1,0)
    dsp.SetLoopbackMode(4,0,1)
    dsp.SetLoopbackMode(4,2,1)

    print('done.')

    sys.stdout.write('Checking DSP ISM Status ... ')
    sys.stdout.flush()
    print('{}'.format(dsp.get_ism_status()))

    print('check DSP ingress status with Host-Far loopback')
    print(dsp.get_line_ingress_status())

    print('checking DSP Tx/Rx BER')

    dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
    dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)

    dsp.SetOtuClientTestPatternCheckerConfig(0,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,1,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
    dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
    
    time.sleep(3)

    i = 0
    # while True:
    for i in range(3):
        dsp.TriggerMonitors()
        time.sleep(2)
        dsp.TriggerMonitors()
        cha_egr = dsp.get_error_correction_statistics(0, 2)
        chc_egr = dsp.get_error_correction_statistics(2, 2)
        cha_ingr = dsp.get_error_correction_statistics(0, 1)
        chc_ingr = dsp.get_error_correction_statistics(2, 1)
        cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
        chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
        cha_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,1)
        chc_ingr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,1)

        print(i)
        print (cha_egr['accum_bit_count'], cha_egr['accum_corrected_error_count'], chc_egr['accum_bit_count'],  chc_egr['accum_corrected_error_count'], cha_egr['accum_uncorrected_codeword_count'],chc_egr['accum_uncorrected_codeword_count'])
        i+=1
        # print(abc.curr_demod(1))
        # time.sleep(1)
        
    
