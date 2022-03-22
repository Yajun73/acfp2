import sys
sys.path.append('..')

import time
import openpyxl
import os

from chameleon.broker import Broker
from chameleon.canopus import Canopus
from chameleon.canopus_api import CanopusApi
from chameleon.flash import Flash
from chameleon.cdm import DriverSPI
from chameleon.ddm import DDM
from chameleon.aout import Aout
from chameleon.ain import Ain
from chameleon.dpin import DPin
from chameleon.abc import ABC
from chameleon.itla import ITLA


b = Broker()
##Port = input("inpurt port:")
Port = '49'
b.port = 'COM' + Port

dsp = Canopus(b)
ca = CanopusApi(dsp)
flash = Flash(b)
abc = ABC(b)
ddm = DDM(b)

def CheckDspApiRes(Res):
    if Res['Status'] == 0:
        print('DSP API Communication Success!')
    else:
        print('DSP API Communication Fail!')


def DspPowerOn():
    DPin(b, 'EN_PS').state = 1
    DPin(b, 'EN_5V_TX').state = 1
    
    rstn = DPin(b, 'DSP_RST_N')
    dsp.power(1)
    rstn.state = 0
    time.sleep(0.001)
    rstn.state = 1

    print("Power Rails Checking ... ")
    print('VDD18: {:.3f}'.format(dsp._vdd18.aval))
    print('VDD: {:.3f}'.format(dsp._vdd.aval))
    print('VDDM: {:.3f}'.format(dsp._vddm.aval))
    print('VDDA: {:.3f}'.format(dsp._vdda.aval))
    print('VDDA12: {:.3f}'.format(dsp._vdda12.aval))

    time.sleep(1)

    dsp.bringup_host_spi()
    dsp.load_firmware()
    print('Verify Successful FW load')
    print(ca.ReadFirmwareInformation())

def DspPowerDown():
    DPin(b, 'EN_PS').state = 0
    DPin(b, 'EN_5V_TX').state = 0

def DSPConfig(SignalType):
    CheckDspApiRes(ca.SetHostBallMap([0,1,2,3],[0,1,2,3]))
    
##    if SignalType == 'OTL':
##        CheckDspApiRes(ca.SetTransceiverMode(0,6,40,48,8,22140,0,2,0,[1,1,1,1],[6,6,6,6],0))
##    elif SignalType == '400GE':
##        CheckDspApiRes(ca.SetTransceiverMode(0,6,40,48,8,7200,0,2,0,[6,6,6,6],[6,6,6,6],0))
##    elif SignalType == 'test':
##        CheckDspApiRes(ca.SetTransceiverMode(0,6,40,48,8,7200,0,2,0,[2,2,2,2],[4,4,4,4],0))
        
##    CheckDspApiRes(ca.SetHostIngressLanePolarity(153))
##    CheckDspApiRes(ca.SetHostEgressLanePolarity(251))
##
##    HostFilterCoeffs = [[-50, 380, 15],   ##Need readjust
##                        [-50, 400, 15],
##                        [-50, 400, 15],
##                        [-40, 400, 15],
##                        [-40, 400, 15],
##                        [-50, 400, 15],
##                        [-40, 400, 35],
##                        [-65, 400, 45]]
##    
##    for lane in range(8):
##        CheckDspApiRes(ca.SetHostIngressFilterCoefficients(lane,HostFilterCoeffs[lane],1000,2000))
##        CheckDspApiRes(ca.RelinkHostEgress(lane))
##    time.sleep(5)

def HostSideCheck(SignalType,TestTime):
    if SignalType == 'OTL':
        for framer in range(4):
            CheckDspApiRes(ca.SetOtuClientTestPatternGeneratorConfig(framer,1,0,0,1))
            CheckDspApiRes(ca.SetOtuClientTestPatternCheckerConfig(framer,2,0,1))
    elif SignalType == '400GE':
        CheckDspApiRes(ca.SetPcsTestPatternGeneratorConfig(4,1,1,1))
        CheckDspApiRes(ca.SetPcsTestPatternCheckerConfig(4,1,1,1))

    time.sleep(5)
    CheckDspApiRes(ca.TriggerMonitors())
    time.sleep(1)
    CheckDspApiRes(ca.TriggerMonitors())
    time.sleep(1)
    CheckDspApiRes(ca.TriggerMonitors())
    time.sleep(1)

    TimeStart = time.time()
    for cycle in range(60):
        CheckDspApiRes(ca.TriggerMonitors())
        time.sleep(0.2)
        
        if SignalType == 'OTL':
            for framer in range(4):
                TestPatternStatistics = ca.GetOtuTestPatternCheckerStatistics(framer,2)
                FECStatistics = ca.GetErrorCorrectionStatistics(framer,2)
                PreFECBer = FECStatistics['accum_corrected_error_count']/FECStatistics['accum_bit_count']
                PostFEC = FECStatistics['accum_uncorrected_codeword_count']
                
                if (TestPatternStatistics['accum_prbs_error_count'] > 0 or TestPatternStatistics['accum_prbs_bit_count'] < 100e9) \
                   or(PostFEC!= 0 or PreFECBer > 1e-7):
                    print('Test Fail!!')
                    return 0
                
            print('Test cycle %d Pass'%(cycle))
            
                
        elif SignalType == '400GE':
            TestPatternStatistics = ca.GetPcsTestPatternCheckerStatistics(4,2)
            FECStatistics = ca.GetErrorCorrectionStatistics(4,2)
            PreFECBer = FECStatistics['accum_corrected_error_count']/FECStatistics['accum_bit_count']
            PostFEC = FECStatistics['accum_uncorrected_codeword_count']
            
            if (TestPatternStatistics['accum_error_count'] > 0 or TestPatternStatistics['accum_bit_count'] < 400e9) \
                or (PostFEC!= 0 or PreFECBer > 1e-7):
                print('Test Fail!!')
                return 0            
            print('Test cycle %d Pass'%(cycle))

        if (time.time() - TimeStart) > TestTime:
            break
                

DspPowerDown()
DspPowerOn()
DSPConfig('OTL')
##DSPConfig('test')
##HostSideCheck('OTL',100)

##DspPowerDown()
##DspPowerOn()
##DSPConfig('400GE')
##HostSideCheck('400GE',100)

