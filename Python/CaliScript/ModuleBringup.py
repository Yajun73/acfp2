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
Port = '17'
b.port = 'COM' + Port

dsp = Canopus(b)
ca = CanopusApi(dsp)
flash = Flash(b)
abc = ABC(b)
ddm = DDM(b)

def CheckModulRegVal(RegAddr,RegVal):
    ReadVal = 0
    Flag = 0
    i = 0
    while(i < 120):        
        i = i + 1
        print('Check Cycle:',i)
        ReadVal = b.mdio_read(RegAddr)                
        if ReadVal == RegVal:
            Flag = 1 
            print('Check Done')
            break
        else:
            time.sleep(1)
            
        if i == 360:                
            print('Check timeout')
    return Flag

def CheckDspApiRes(Res):
    if Res['Status'] == 0:
        print('DSP API Communication Success!')
    else:
        print('DSP API Communication Fail!')

def SaveConfTab(Path):
    b.MOD_LOPWR = 1
    time.sleep(1)
    from chameleon.common import downloadConfigFile
    FileName = Path
    downloadConfigFile(flash, FileName)
    b.pin_set('MRST',0)
    time.sleep(1)

def PowerUp():     
    b.pin_set('MRST',1)
    time.sleep(1)
    b.pin_set('LPW',0)
    b.pin_set('TXD',0)
    time.sleep(2)
    if (CheckModulRegVal(0xb016,0x20)):
        print('Module is Ready')

def SetDriverGain(GainList):    
    for Lane in range(4):
        DriverSPI(b).gain_set(lane,GainList[Lane])
        
def GetDriverGain():
    Gain = []
    for Lane in range(4):
        Gain.append(DriverSPI(b).gain_get(Lane))
    return Gain

def GetLineEgressLowSrFilterCoefficients(Lane):
    Res = ca.GetLineEgressLowSrFilterCoefficients(Lane)
    for i in range(len(Res['coefficients'])):
        if Res['coefficients'][i]>>8:
            Res['coefficients'][i] = Res['coefficients'][i] - 0x200        
    return Res['coefficients']

def SetLineEgressLowSrFilterCoefficients(Coefficients):
    if len(Coefficients) != 7:
        print('Coeffs length err!')
        return 0
    Coefficients = [x&0x1FF for x in Coefficients]
    Res = ca.SetLineEgressLowSrFilterCoefficients(lane)

def SetICROA(lane,Voltage):
    OADacList = ['OA_XI','OA_XQ','OA_YI','OA_YQ']    
    DacOA = Aout(b,OADacList[lane])
    DacOA.aval = Voltage

def GetICROA(lane):
    OADacList = ['OA_XI','OA_XQ','OA_YI','OA_YQ']    
    DacOA = Aout(b,OADacList[lane])
    return (DacOA.aval)

def ModulePowerUp(state = 1):
    b.pin_set('MRST',1)
    time.sleep(1)
    b.MOD_LOPWR = 1
    time.sleep(1)

    PinList = ['EN_PS',
               'EN_5V_TX',
               'EN_N4V',
               'EN_3V3_DRV',
               'EN_3V3_TEC',
               'EN_4V_DRV']

    for Pin in PinList:
        DPin(b, Pin).state = state
    
    
def ITLAInit():
    PinList = ['ITLA_OIF_RST_N',
               'ITLA_DIS',
               'ITLA_OIF_MODSEL'
               ]
    
    DPin(b, PinList[0]).state = 1
    DPin(b, PinList[2]).state = 0
    DPin(b, PinList[2]).state = 1
    DPin(b, PinList[2]).state = 0
    DPin(b, PinList[1]).state = 0

def DspPowerOn():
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
    print(dsp.read_firmware_information())

def DSPConfig():
    CheckDspApiRes(ca.SetHostBallMap([0,1,2,3],[0,1,2,3]))
    CheckDspApiRes(ca.SetTransceiverMode(0,1,20,0,4,18000,1,1,0,[5,0,5,0],[7,0,7,0],1))

def test():
    Dac = Aout(b,'PH_XI_DAC')
    for i in range(100):
        print(Dac.aval,Dac.dval,sep = '\t')

def HostTest():
##    ca.SetHostUnframedTestPatternGeneratorConfig(1,0,0,0)
##    ca.SetHostUnframedTestPatternGeneratorConfig(2,0,0,0)
##    ca.SetHostUnframedTestPatternCheckerConfig(1,0,0,0)
##    ca.SetHostUnframedTestPatternCheckerConfig(2,0,0,0)
    
    ca.SetHostEgressLanePolarity(0b11111011)
    ca.SetHostIngressLanePolarity(0b10011001)
    
    #2,3 [-70,500,30]
    lane = 5
    ca.SetHostIngressFilterCoefficients(lane,[-40,400,10],1000,2000)
    ca.RelinkHostEgress(lane)
    time.sleep(5)
    print(ca.GetHostPulseResponse(lane))
    print(ca.GetHostRxStatus(lane))
    print(ca.GetErrorCorrectionStatistics(2,2))

def ILTATemps():
    itla.read(0x58)
    for i in range(4):
        print(itla.read(0xB))

def AbcPidSet():
    vals = (1e-6,2.5e-6,0,-1000.0,1000.0)
    abc.pid_set(1,vals)
    abc.pid_set(2,vals)
    abc.pid_set(4,vals)
    abc.pid_set(5,vals)
    vals = (2e-5,5e-5,0,-100.0,100.0)
    abc.pid_set(0,vals)
    abc.pid_set(3,vals)

def TECMonitor():
    TEC_DAC = Aout(b,'TEC_DAC')
    VTEC_ADC = Ain(b, 'VTEC')
    ITEC_ADC = Ain(b, 'ITEC')
    TEC_TEMP = Ain(b, 'MOD_THERM_ADC')
    for i in range(1000):
        CaseTemp = ddm.case_temp
        TEC_V = (VTEC_ADC.aval - 1.25)/0.25
        TEC_I = (ITEC_ADC.aval - 1.25)/0.525
        print('CaseTemp:%2.3f TEC_TEMP:%2.3f Tec_V:%1.4f Tec_I:%1.4f'%(CaseTemp,TEC_TEMP.aval,TEC_V,TEC_I),sep = '\t')
        time.sleep(1)

##TECMonitor()
        

##PreEmp = [-20,115]
##CaliCase.TX_PreEmphasis(b,PreEmp)

##coeff = [-2,7,-15,60,8,-9,4]
##
####coeff = [-2,-9,2,60,-6,5,0]
##
##
##coeff = [x&0x1FF for x in coeff]
##for i in range(4):
##    ca.SetLineEgressLowSrFilterCoefficients(i,coeff)

##AbcPidSet()
##ILTATemps()
##HostTest()

##ModulePowerUp()
##DspPowerOn()
##DSPConfig()
##ITLAInit()
##ModulePowerUp()

        
