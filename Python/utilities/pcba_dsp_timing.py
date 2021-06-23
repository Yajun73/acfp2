'''
python pcba_dsp_timing.py
'''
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

def dsp_power_on(b, dsp, log):
    #Phase 2: Host SPI Communication Bring Up
    epoch = time.time()
    sys.stdout.write('Phase 2: Host SPI Communication Bring Up ... ')
    sys.stdout.flush()
    dsp.bringup_host_spi()
    print('{:.3f} s'.format(time.time() - epoch))
    log.write('{},{:.3f},'.format(time.strftime("%Y%m%d%H%M%S"), time.time() - epoch))    

    #Phase 3: Load and Boot Firmware
    epoch = time.time()
    sys.stdout.write('Phase 3: Load and Boot Firmware ... ')
    sys.stdout.flush()
    dsp.load_firmware()
    print('{:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))        

    epoch = time.time()
    #Step 5: Verify Successful FW load
    print('Verify Successful FW load')
    regv = dsp.rr(0x0800005c)
    print('0x0800005c = {}'.format(regv))

    #Phase 4: Check Firmware Response (optional)
    sys.stdout.write('Check Firmware API Response with Echo ... ')
    sys.stdout.flush()
    data = secrets.token_bytes(504)
    response = dsp.Echo(data)
    print('{:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))        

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
    print('Phase 7: Power-Down ...')
    dsp.power(0)
    rst.state = 0

def dsp_configure(b, log):
    epoch = time.time()
    rsp = dsp.SetHostBallMap(0x03020100, 0x03020100)
    if(rsp[2:] == b'\x00\x00'):
        print('Set Ball Map Successful!')
    else:
        print('Set Ball Map ... Fail!')
        return 0
    print('SetHostBallMap {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))    
    
    epoch = time.time()
    rsp = dsp.SetTransceiverMode(0,1,20,0,4,17000,1,1,0,0x00000202,0x00000404,0)
    if(rsp[2:] == b'\x00\x00'):
        print('Set Transceiver Mode Successful, Response:', rsp)
    else:
        print('Set Transceiver Mode Fail!, Response:', rsp)
        return 0
    print('SetTransceiverMode {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))

    rsp = dsp.GetTransceiverMode()
    print('GetTransceiverMode Response:', rsp)

    transceiver_mode = dsp.get_transceiver_mode()
    print(transceiver_mode)
    
    epoch = time.time()
    dsp.SetLineEgressHighSrPulseShaping(0, 2, 0)
    dsp.SetLineEgressHighSrPulseShaping(1, 2, 0)
    dsp.SetLineEgressHighSrPulseShaping(2, 2, 0)
    dsp.SetLineEgressHighSrPulseShaping(3, 2, 0)
    print('SetLineEgressHighSrPulseShaping {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))
    
    epoch = time.time()
    dsp.SetLineEgressHighSrLaneAmplitude(0, 39321)
    dsp.SetLineEgressHighSrLaneAmplitude(1, 39321)
    dsp.SetLineEgressHighSrLaneAmplitude(2, 39321)
    dsp.SetLineEgressHighSrLaneAmplitude(3, 39321)
    print('SetLineEgressHighSrLaneAmplitude {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))

    epoch = time.time()
    dsp.SetLineEgressHighSrLaneSkew(0, 0)
    dsp.SetLineEgressHighSrLaneSkew(1, -29)
    dsp.SetLineEgressHighSrLaneSkew(2, -73)
    dsp.SetLineEgressHighSrLaneSkew(3, -101)
    print('SetLineEgressHighSrLaneSkew {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))

    epoch = time.time()
    coefs = [0] * 28 + [-30, 115, -20] + [0] * 29
    dsp.SetLineEgressHighSrPreEmphasis(0, coefs, 1)
    dsp.SetLineEgressHighSrPreEmphasis(1, coefs, 1)
    dsp.SetLineEgressHighSrPreEmphasis(2, coefs, 1)
    dsp.SetLineEgressHighSrPreEmphasis(3, coefs, 1)
    print('SetLineEgressHighSrPreEmphasis {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))
    
    epoch = time.time()
    dsp.SetLineIngressSkew(0, -4)
    dsp.SetLineIngressSkew(1, 10)
    print('SetLineIngressSkew {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))
    
    epoch = time.time()
    rsp = dsp.SetHostIngressLanePolarity(0x62)
    if(rsp[2:3] == b'\x00'):
        print('Set Ingress Lane Polarity ... Successful!')
    else:
        print('Set Ingress Lane Polarity ... Fail!')
        print('SetHostIngressLanePolarity Response is:', rsp)        
        return 0
    print('SetHostIngressLanePolarity {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f},'.format(time.time() - epoch))
        
    epoch = time.time()
    coefs = [-50, 700, 50]
    dsp.SetHostIngressFilterCoefficients(0, coefs, 1000, 2000);
    dsp.SetHostIngressFilterCoefficients(1, coefs, 1000, 2000);
    rsp = dsp.SetHostIngressFilterCoefficients(2, coefs, 1000, 2000);
    print(rsp)
    dsp.SetHostIngressFilterCoefficients(3, coefs, 1000, 2000);
    dsp.SetHostIngressFilterCoefficients(4, coefs, 1000, 2000);
    dsp.SetHostIngressFilterCoefficients(5, coefs, 1000, 2000);
    dsp.SetHostIngressFilterCoefficients(6, coefs, 1000, 2000);
    dsp.SetHostIngressFilterCoefficients(7, coefs, 1000, 2000);    
    print('SetHostIngressFilterCoefficients {:.3f} s'.format(time.time() - epoch))
    log.write('{:.3f} \n'.format(time.time() - epoch))
        
    time.sleep(2)
    print('DSP Boot Successfull!')
    return 1
    

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Module Firmware Upgrade Utility')
    parser.add_argument('-p',
                        '--port',
                        action='store',
                        default='COM19',
                        help='COM Port Name of Host-EVB.')
    arguments = parser.parse_args()

    broker = Broker()
    broker.port = arguments.port
    dsp=Canopus(broker)
    psen = DPin(broker, 'PS_EN')
    en5vtx = DPin(broker, 'EN_5V_TX')
    rstn = DPin(broker, 'DSP_RST_N')
    psen.state = 1
    en5vtx.state = 1
    
    log_file = open("../runtime/dsp-timing-log-{}.csv".format(time.strftime("%Y%m%d%H%M%S")), 'w')
    log_file.write("Time, Host SPI Communication Bring Up, Load and Boot Firmware, "\
                "Echo, SetHostBallMap, "\
                "SetTransceiverMode, SetLineEgressHighSrPulseShaping x4, "\
                "SetLineEgressHighSrLaneAmplitude x4, SetLineEgressHighSrLaneSkew x4, "\
                "SetLineEgressHighSrPreEmphasis x4, SetLineIngressSkew x2, "\
                "SetHostIngressLanePolarity, SetHostIngressFilterCoefficients x8\n")
    
    for i in range(5):
        dsp_power(broker, dsp, rstn)        
        time.sleep(0.1)
        dsp_power_on(broker, dsp, log_file)
        
        ret = dsp_configure(broker, log_file)
        if ret == 0:
            sys.exit(0)

        dsp.SetOtuClientTestPatternGeneratorConfig(0,1,7,0,1)
        dsp.SetOtuClientTestPatternGeneratorConfig(1,1,7,0,1)
        dsp.SetOtuClientTestPatternCheckerConfig(0,2,7,1)
        dsp.SetOtuClientTestPatternCheckerConfig(1,2,7,1)
        print("PRBS Seting Pass!!")

        dsp_power_down(broker, dsp, rstn)
