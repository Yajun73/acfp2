import sys
sys.path.append("..")
import argparse
import math
import os
import struct
import secrets
import time
import random

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.dpin import DPin

def dsp_power_on(b, dsp):
    sys.stdout.write('Powering up DSP ... ')
    sys.stdout.flush()

    dsp = Canopus(b)

    dsp.startup()
    while 9 != dsp.state(): pass
    sys.stdout.write('Done.\n')

    time.sleep(5)

def dsp_power_down(b, dsp, rst):
    print('Final: Power-Down ...')
    dsp.power(0)
    rst.state = 0

    # print("Power Rails Checking ... ")
    # print('VDD18: {:.3f}'.format(dsp._vdd18.aval))
    # print('VDD: {:.3f}'.format(dsp._vdd.aval))
    # print('VDDM: {:.3f}'.format(dsp._vddm.aval))
    # print('VDDA: {:.3f}'.format(dsp._vdda.aval))
    # print('VDDA12: {:.3f}'.format(dsp._vdda12.aval))

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Module Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM13',
                        help='COM Port Name of Host-EVB.')
    arguments = parser.parse_args()

    broker = Broker()
    broker.port = arguments.port
    dsp=Canopus(broker)
    sys.stdout.write('Enable PS_EN and EN_5V_TX ... ')
    sys.stdout.flush()
    psen = DPin(broker, 'PS_EN')
    en5vtx = DPin(broker, 'EN_5V_TX')
    rstn = DPin(broker, 'DSP_RST_N')
    psen.state = 1
    en5vtx.state = 1
    print("done.")

    log_file = open("Chameleon-PCBA-Test-log-{}_{}.csv".format(time.strftime("%Y%m%d%H%M%S"), arguments.port), 'w')
    log_file.write("Time, Case, CHA BITs_Egress, CHA ERRORs_Egress, "\
                    "CHC BITs_Egress, CHC ERRORs_Egress, "\
                    "CHA Post_Egress, CHC Post_Egress, "\
                    "CHA PRBS_BITs_Egress, CHA PRBS_ERRORs_Egress, "\
                    "CHC PRBS_BITs_Egress, CHC PRBS_ERRORs_Egress, "\
                    "Amplitude_HI, Amplitude_HQ, Amplitude_VI, Amplitude_VQ, Boot_time\n")
    broker.enter_vendor_password()                    
    broker.mdio_write_bit(0x9016, 11, 1) # disable AVS                    
    for Cycle_time in range (0, 6, 1):
        print('Test Cycle:', Cycle_time)
        for case in range (0, 2, 1):
            sys.stdout.write('Configure Ball Map and framer ... ')
            sys.stdout.flush()
            if case == 0:
                broker.mdio_write(0x9006, 0x0001)
                broker.mdio_write(0x9005, 0x0001)
                broker.mdio_write(0x9000, 0x0001)
            elif case == 1:
                broker.mdio_write(0x9006, 0x0203)
                broker.mdio_write(0x9005, 0x0006)
                broker.mdio_write(0x9000, 0x0001)
            sys.stdout.write('Done.\n')
            start_time = time.time()
            
            dsp_power_on(broker, dsp)

            boot_time = time.time()-start_time
            print('{:3f} s'.format(boot_time))
            time.sleep(3)
            print('{}'.format(dsp.get_transceiver_mode()))
            
            sys.stdout.write('Configure PRBS Gen ... ')
            sys.stdout.flush()
            if case == 0:
                dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
                dsp.SetOtuClientTestPatternGeneratorConfig(1,1,7,0,1)

                dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
                dsp.SetOtuClientTestPatternCheckerConfig(1,2,7,1)
            else:
                dsp.SetOtuClientTestPatternGeneratorConfig(2,1,7,0,1)
                dsp.SetOtuClientTestPatternGeneratorConfig(3,1,7,0,1)

                dsp.SetOtuClientTestPatternCheckerConfig(2,2,7,1)
                dsp.SetOtuClientTestPatternCheckerConfig(3,2,7,1)
            print("PRBS Seting Pass!!")

            for i in range(0, 2, 1):
                print("Case:", case, " Ready to check Status!")
                dsp_rx = dsp.get_lineingressstatus()
                print('LineSideAmplitude: HI = ', dsp_rx['amplitude_hi'], '  HQ = ', dsp_rx['amplitude_hq'], '  VI = ', dsp_rx['amplitude_vi'], '  VQ = ', dsp_rx['amplitude_vq'])
                maximum = max(dsp_rx['amplitude_hi'], dsp_rx['amplitude_hq'], dsp_rx['amplitude_vi'], dsp_rx['amplitude_vq'])
                minimum = min(dsp_rx['amplitude_hi'], dsp_rx['amplitude_hq'], dsp_rx['amplitude_vi'], dsp_rx['amplitude_vq'])
                if i > 0:
                    if (math.fabs(maximum - minimum) < 0.01) and maximum < 0.01:
                        print('Case:', case, ' LineSide DC_Offset test ... PASS!')
                    else:
                        print('Case:', case, ' LineSide DC_Offset test ... FAIL!')
                time.sleep(5)
                dsp.TriggerMonitors()
                time.sleep(1)
                dsp.TriggerMonitors()
                if case == 0:
                    cha_egr = dsp.get_error_correction_statistics(0, 2)
                    chc_egr = dsp.get_error_correction_statistics(1, 2)
                    cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(0,2)
                    chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(1,2)
                    if i > 0:
                        if cha_egr['accum_bit_count'] != 0 and chc_egr['accum_bit_count'] !=0:
                            if cha_egr['accum_uncorrected_codeword_count'] == 0 and chc_egr['accum_uncorrected_codeword_count'] == 0:
                                print('Case', case, ': Client Side Connectivity test ... PASS!')
                            else:
                                print('Case', case, ': Client Side Connectivity test ... FAIL!')
                        else:
                            print('Client Side Framer PRBS counter issue, Please Re-Start Test')
                else:
                    cha_egr = dsp.get_error_correction_statistics(2, 2)
                    chc_egr = dsp.get_error_correction_statistics(3, 2)
                    cha_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(2,2)
                    chc_egr_prbs = dsp.get_OtuTestPatternCheckerStatistics(3,2)
                    if i > 0:
                        if cha_egr['accum_bit_count'] != 0 and chc_egr['accum_bit_count'] !=0:
                            if cha_egr['accum_uncorrected_codeword_count'] == 0 and chc_egr['accum_uncorrected_codeword_count'] == 0:
                                print('Case', case, ': Client Side Connectivity test PASS!')
                            else:
                                print('Case', case, ': Client Side Connectivity test FAIL!')
                        else:
                            print('Client Side Framer PRBS counter issue, Please Re-Start Test')
                log_file.write('{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n'.format(
                            time.strftime("%Y%m%d%H%M%S"),
                            case,
                            cha_egr['accum_bit_count'],
                            cha_egr['accum_corrected_error_count'],
                            chc_egr['accum_bit_count'],
                            chc_egr['accum_corrected_error_count'],
                            cha_egr['accum_uncorrected_codeword_count'],
                            chc_egr['accum_uncorrected_codeword_count'],
                            cha_egr_prbs['accum_prbs_bit_count'],
                            cha_egr_prbs['accum_prbs_error_count'],
                            chc_egr_prbs['accum_prbs_bit_count'],
                            chc_egr_prbs['accum_prbs_error_count'],
                            dsp_rx['amplitude_hi'],
                            dsp_rx['amplitude_hq'],
                            dsp_rx['amplitude_vi'],
                            dsp_rx['amplitude_vq'],
                            boot_time))
            dsp_power_down(broker, dsp, rstn)
            
