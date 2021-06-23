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
from chameleon.canopus_api_old import CanopusApi
from chameleon.common import dumpHex

def dsp_power_on(b, dsp):
    #Phase 2: Host SPI Communication Bring Up
    epoch = time.time()
    sys.stdout.write('Phase 2: Host SPI Communication Bring Up ... ')
    sys.stdout.flush()
    dsp.bringup_host_spi()
    print('{:.3f} s'.format(time.time() - epoch))

    #Phase 3: Load and Boot Firmware
    epoch = time.time()
    sys.stdout.write('Phase 3: Load and Boot Firmware ... ')
    sys.stdout.flush()
    dsp.load_firmware()
    print('{:.3f} s'.format(time.time() - epoch))

    #Step 5: Verify Successful FW load
    print('Verify Successful FW load')
    regv = dsp.rr(0x0800005c)
    print('0x0800005c = {}'.format(regv))

    #Phase 4: Check Firmware Response (optional)
    epoch = time.time()
    sys.stdout.write('Check Firmware API Response with Echo ... ')
    sys.stdout.flush()
    data = secrets.token_bytes(504)
    response = dsp.Echo(data)
    print('{:.3f} s'.format(time.time() - epoch))

    print(dsp.read_firmware_information())
    return (response, data)

def dsp_power(b, dsp, rst):
    print('Phase 1: Power-Up and Hardware Reset...')
    dsp.power(1)
    rst.state = 0
    time.sleep(0.001)
    rst.state = 1

    print("Power Rails Checking ... ")
    print('VDD18: {:.3f}'.format(dsp._vdd18.aval))
    print('VDD: {:.3f}'.format(dsp._vdd.aval))
    print('VDDM: {:.3f}'.format(dsp._vddm.aval))
    print('VDDA: {:.3f}'.format(dsp._vdda.aval))
    print('VDDA12: {:.3f}'.format(dsp._vdda12.aval))

def dsp_power_down(b, dsp, rst):
    print('Final: Power-Down ...')
    dsp.power(0)
    rst.state = 0

def dsp_configure(b, case, response, data):
    if response[4:] == data:
        if case == 0:
            rsp = dsp.SetHostBallMap(0x03020100, 0x03020100)
            if(rsp[2:] == b'\x00\x00'):
                print('Set Ball Map Successful!')
            else:
                print('Set Ball Map ... Fail!')
                pass
            
            rsp = dsp.SetTransceiverMode(0,1,20,0,4,17000,1,1,0,0x00000202,0x00000404,0)
            if(rsp[2:] == b'\x00\x00'):
                print('Set Transceiver Mode Successful!')
            else:
                print('Set Transceiver Mode ... Fail!')
                pass
        else :
            rsp = dsp.SetHostBallMap(0x03020100, 0x03020100)
            if(rsp[2:] == b'\x00\x00'):
                print('Set Ball Map ...  Successful!')
            else:
                print('Set Ball Map ... Fail!')
                pass
            
            rsp = dsp.SetTransceiverMode(0,1,20,0,4,17000,1,1,0,0x02020000,0x04040000,0)
            if(rsp[2:] == b'\x00\x00'):
                print('Set Transceiver Mode ... Successful!')
            else:
                print('Set Transceiver Mode ... Fail!')
                pass

        stm = dsp.get_transceiver_mode()
        print(stm)
        
        dsp.SetLineEgressHighSrPulseShaping(0, 2, 1)
        dsp.SetLineEgressHighSrPulseShaping(1, 2, 1)
        dsp.SetLineEgressHighSrPulseShaping(2, 2, 1)
        dsp.SetLineEgressHighSrPulseShaping(3, 2, 1)

        dsp.SetLineEgressHighSrLaneAmplitude(0, 39321)
        dsp.SetLineEgressHighSrLaneAmplitude(1, 39321)
        dsp.SetLineEgressHighSrLaneAmplitude(2, 39321)
        dsp.SetLineEgressHighSrLaneAmplitude(3, 39321)
    
        dsp.SetLineEgressHighSrLaneSkew(0, 0)
        dsp.SetLineEgressHighSrLaneSkew(1, -23)
        dsp.SetLineEgressHighSrLaneSkew(2, -73)
        dsp.SetLineEgressHighSrLaneSkew(3, -115)

        # coefs = [0] * 28 + [-30, 115, -20] + [0] * 29
        # coefs = [0] * 28 + [-30 & 0xff, 115, -20 & 0xff] + [0] * 29
        coefs = [0] * 28 + [-20 & 0xff, 115, -20 & 0xff] + [0] * 29
        dsp.SetLineEgressHighSrPreEmphasis(0, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(1, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(2, coefs, 1)
        dsp.SetLineEgressHighSrPreEmphasis(3, coefs, 1)

        dsp.SetLineIngressSkew(0, -4)
        dsp.SetLineIngressSkew(1, 10)

        rsp = ca.SetHostIngressLanePolarity(153)  # 0x62
        if rsp['Status'] == 0:
            print('Set Ingress Lane Polarity ... Successful!')
        else:
            print('SetHostIngressLanePolarity fail:', rsp)

        coefs = [-50, 700, 50]
        dsp.SetHostIngressFilterCoefficients(0, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(1, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(2, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(3, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(4, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(5, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(6, coefs, 1000, 2000)
        dsp.SetHostIngressFilterCoefficients(7, coefs, 1000, 2000)    

        time.sleep(5)
        print('DSP Boot Successfull!')
        return 1
    else:
        print("DSP echo Failure!")
        # dumpHex('data=', data)
        # dumpHex('response=', response)
        return 0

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
    ca = CanopusApi(dsp)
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
    broker.mdio_write_bit(0x9016, 11, 1) # disable AVS                    

    for Cycle_time in range (0, 200, 1):
        print('Test Cycle:', Cycle_time)

        for case in range (0, 2, 1):
            dsp_power(broker, dsp, rstn)
            time.sleep(2)
            start_time = time.time()

            (rsps, data) = dsp_power_on(broker, dsp)
            rtn = dsp_configure(broker, case, rsps, data)
            if rtn == 0 :
                print('dsp_configure fail.')
                sys.exit(0)

            boot_time = time.time()-start_time
            print('{:3f} s'.format(boot_time))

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
                    # cha_egr1 = ca.GetErrorCorrectionStatistics(0, 2)
                    # chc_egr1 = ca.GetErrorCorrectionStatistics(1, 2)
                    if i > 0:
                        if cha_egr['accum_bit_count'] != 0 and chc_egr['accum_bit_count'] !=0:
                            if cha_egr['accum_uncorrected_codeword_count'] == 0 and chc_egr['accum_uncorrected_codeword_count'] == 0:
                                print('Case', case, ': Client Side Connectivity test ... PASS!')
                            else:
                                print('Case', case, ': Client Side Connectivity test ... FAIL!', cha_egr['accum_uncorrected_codeword_count'], chc_egr['accum_uncorrected_codeword_count'])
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
                                print('Case', case, ': Client Side Connectivity test ... FAIL!', cha_egr['accum_uncorrected_codeword_count'], chc_egr['accum_uncorrected_codeword_count'])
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

