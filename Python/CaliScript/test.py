import sys
sys.path.append('..')

import ctypes
import math
import csv
import os
import struct
import time

from chameleon.broker import Broker
from chameleon.abc import ABC
from chameleon.apc import APC
from CaliCase import CALICASE
from ConfigTab import CONFIGTAB


b = Broker()
##Port = input("inpurt port:")
Port = '17'
b.port = 'COM' + Port

abc = ABC(b)
apc = APC(b)
CaliCase = CALICASE(b)
ConfigTab = CONFIGTAB()

def AbcPidSet():
    vals = (1.5e-6,2.5e-6,0,-15000.0,15000.0)
    abc.pid_set(1,vals)
    abc.pid_set(2,vals)
    abc.pid_set(4,vals)
    abc.pid_set(5,vals)
    vals = (2e-5,3.3e-5,0,-500.0,500.0)
    abc.pid_set(0,vals)
    abc.pid_set(3,vals)

def LowSrFilter():
##    coeff = [-2,7,-15,60,8,-9,4]  #init
##    coeff = [2,-5,8,60,-10,6,0]
    coeff = [2,-5,5,60,-10,7,2]
    
    CaliCase.TX_LowSrFilterCoeff(coeff)

def HighSrFilter():
    Coeff = [-25,115]
    CaliCase.TX_HighSrPreEmphasis(Coeff)


##HighSrFilter()
##LowSrFilter()
##AbcPidSet()

##[CaliDataDict,CaliItemName] = ConfigTab.CaliDataInit()
##Path = 'test'
##
##ConfigTab.CaliDataUpdate(Path,'Common',[CaliDataDict,CaliItemName])

##CaliCase.Tx_Mute([0,0,0,0])
##CaliCase.Tx_DriverPKDTarSet(Tar=60,DacSetInit=80,offset=2,StepInit=10)
##CaliCase.Tx_DriverGainSweep(Path = None,scope = 20, Step = 4)
##print(CaliCase.Rx_TIAOAInit(32,0.18))
##print(CaliCase.Rx_TIAOASweep(Path = None,Mid = None,scope = 0.16,Step = 0.03))
##print(CaliCase.Tx_SkewSweep(Path = None, SkewInit = [0,-80,-189,-318], scope = 0.1, step = 0.02))

##print(CaliCase.Rx_SkewSweep(Path = None,SkewInit = [-2,12],scope = 8))
