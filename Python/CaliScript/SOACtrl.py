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
from chameleon.apc import APC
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
apc = APC(b)

def VOA_ATT(VOAVOL):
    TX_VOA_VOL_List = [0, 1, 1.5, 2, 3, 4, 7]
    TX_VOA_ATT_List = [0,0.225,0.88,2.358,8.569,18.921,51.562]

    if VOAVOL == TX_VOA_VOL_List[6]:
        FitIndex = 6
    else:        
        for i in range(6):
            if TX_VOA_VOL_List[i] <= VOAVOL < TX_VOA_VOL_List[i + 1]:
                FitIndex = i
                
    k = (TX_VOA_ATT_List[FitIndex + 1] - TX_VOA_ATT_List[FitIndex])/ (TX_VOA_VOL_List[FitIndex + 1] - TX_VOA_VOL_List[FitIndex])
    VOA_Att = k * (VOAVOL - TX_VOA_VOL_List[FitIndex]) + TX_VOA_ATT_List[FitIndex]

    return VOA_Att


def SOA_Loop(TxPowerTar):
    DefaultTxPower = -4
    SOA_Init = 0.3
    VOAInit = 4 

    SOADAC = Aout(b, 'SOA_DAC')
    VOADAC = Aout(b, 'TX_VOA_DAC')
        
    SOADAC.aval = SOA_Init
    
    while(1):
        TimePoint = time.time()
        VOAVol = VOADAC.aval
        VOA_ATT = VOA_ATT(VOAVol)
        if 0.2 <= VOA_ATT <= 0.6:  ## 0.4±0.2
            SOAAdjust_Flag = 0
        elif VOA_ATT < 0.2:
            SOAAdjust_Flag = 1
        else:
            SOAAdjust_Flag = -1

        SOASet = SOA_Init + SOAAdjust_Flag * 0.01
        if SOASet > 500:
            SOASet = 500
        if SOASet < 0:
            SOASet = 0
        SOADAC.aval = SOASet
        








        
