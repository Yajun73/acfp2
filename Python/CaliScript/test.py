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


b = Broker()
##Port = input("inpurt port:")
Port = '17'
b.port = 'COM' + Port

abc = ABC(b)
apc = APC(b)
CaliCase = CALICASE(b)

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
    coeff = [-2,7,-15,60,8,-9,4]  #init
    coeff = [-1,6,-10,60,8,-5,0]
    
    CaliCase.TX_LowSrFilterCoeff(coeff)

    

##LowSrFilter()
##AbcPidSet()

##CaliCase.Tx_Mute([0,0,0,0])
##CaliCase.Tx_DriverPKDTarSet(Tar=60,DacSetInit=80,offset=2,StepInit=10)
##CaliCase.Tx_DriverGainSweep(Path = None,scope = 20, Step = 4)
##print(CaliCase.Rx_TIAOAInit(32,0.18))
##print(CaliCase.Rx_TIAOASweep(Path = None,Mid = None,scope = 0.12,Step = 0.02))

print(0.136/12/(10**(-0.01/10))*1e3)
    
